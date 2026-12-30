#include "GestureBindings.h"
#include "GestureEffects.h"
#include "HomeAssistant.h"
#include <Preferences.h>
#include <limits.h>
#include <string.h>

namespace {
Preferences storage, previousStorage, legacyStorage;
SemaphoreHandle_t saveMutex = nullptr;
portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;
GestureBindingState state = {};

int activeCount() {
    const int n = gesture_model_count();
    if (n < 0) return 0;
    return n > kMaxGestureClasses ? kMaxGestureClasses : n;
}

bool validActions(const int8_t *values, int count = activeCount(), bool legacy = false) {
    if (!values || count < 1 || count > kMaxGestureClasses) return false;
    for (int i = 0; i < count; ++i) {
        if (values[i] < -1 || values[i] > kLastGestureAction || (!legacy && gesture_action_retired(values[i])))
            return false;
    }
    return true;
}

bool validEffects(const int8_t *values, int count = activeCount()) {
    if (!values || count < 1 || count > kMaxGestureClasses) return false;
    for (int i = 0; i < count; ++i) {
        if (!gesture_effect_valid(values[i])) return false;
    }
    return true;
}

bool load(Preferences &prefs, const char *key, int count, bool oldFormat) {
    const int modelCount = activeCount();
    if (count < 1 || count > modelCount) return false;
    uint8_t blob[4 + 2 * kMaxGestureClasses] = {};
    if (oldFormat) {
        const size_t size = static_cast<size_t>(count);
        if (prefs.getBytesLength(key) != size || prefs.getBytes(key, blob, size) != size) return false;
        const int8_t *actions = reinterpret_cast<const int8_t *>(blob);
        if (!validActions(actions, count, true)) return false;
        for (int i = 0; i < count; ++i)
            state.actions[i] = gesture_action_retired(actions[i]) ? -1 : actions[i];
        return true;
    }

    const size_t storedSize = prefs.getBytesLength(key);
    if (storedSize < 6 || storedSize > sizeof(blob) || ((storedSize - 4) & 1u) != 0) return false;
    if (prefs.getBytes(key, blob, storedSize) != storedSize) return false;
    if (blob[0] != 0x4d || blob[1] != 0x57 || blob[2] != 2) return false;
    const int savedCount = blob[3];
    if (savedCount < 1 || savedCount > kMaxGestureClasses ||
        storedSize != static_cast<size_t>(4 + 2 * savedCount)) {
        return false;
    }
    const int8_t *actions = reinterpret_cast<const int8_t *>(blob + 4);
    const int8_t *effects = actions + savedCount;
    if (!validActions(actions, savedCount, true) || !validEffects(effects, savedCount)) return false;
    const int copyCount = savedCount < count ? savedCount : count;
    for (int i = 0; i < copyCount; ++i) {
        state.actions[i] = gesture_action_retired(actions[i]) ? -1 : actions[i];
    }
    memcpy(state.effects, effects, static_cast<size_t>(copyCount));
    return true;
}

bool prefix(Preferences &prefs, bool oldFormat) {
    for (int i = 0; i < gesture_model_fallback_count(); ++i) {
        if (load(prefs, gesture_model_fallback_key(i), gesture_model_fallback_size(i), oldFormat))
            return true;
    }
    return false;
}

bool values(const char *&p, int8_t *out, int maximum) {
    const int count = activeCount();
    if (count < 1) return false;
    for (int i = 0; i < count; ++i) {
        if (*p == '-' && p[1] == '1') {
            out[i] = -1;
            p += 2;
        } else {
            if (*p < '0' || *p > '9') return false;
            int number = *p++ - '0';
            if (*p >= '0' && *p <= '9') {
                if (!number) return false;
                number = number * 10 + *p++ - '0';
            }
            if (number > maximum || (*p >= '0' && *p <= '9')) return false;
            out[i] = static_cast<int8_t>(number);
        }
        if (i < count - 1 && *p++ != ',') return false;
    }
    return true;
}

bool parse(const char *command, int8_t *actions, int8_t *effects, uint32_t &revision, bool allowEffects) {
    const int count = activeCount();
    if (!command || count < 1) return false;
    const char cmdPrefix[] = "web:bindings ";
    if (strncmp(command, cmdPrefix, sizeof(cmdPrefix) - 1)) return false;
    const char *p = command + sizeof(cmdPrefix) - 1;
    if (*p < '0' || *p > '9') return false;
    uint32_t number = 0;
    while (*p >= '0' && *p <= '9') {
        const uint32_t digit = static_cast<uint32_t>(*p++ - '0');
        if (number > (UINT32_MAX - digit) / 10) return false;
        number = number * 10 + digit;
    }
    if (*p++ != ' ') return false;
    int8_t parsedActions[kMaxGestureClasses], parsedEffects[kMaxGestureClasses];
    if (!values(p, parsedActions, kLastGestureAction) || !validActions(parsedActions, count)) return false;
    if (*p == ' ' && allowEffects) {
        ++p;
        if (!values(p, parsedEffects, kGestureEffectMax) || *p) return false;
    } else {
        if (*p) return false;
        auto current = gesture_bindings_state();
        memcpy(parsedEffects, current.effects, static_cast<size_t>(count));
    }
    memcpy(actions, parsedActions, static_cast<size_t>(count));
    if (effects) memcpy(effects, parsedEffects, static_cast<size_t>(count));
    revision = number;
    return true;
}

bool persistLocked(const int8_t *actions, const int8_t *effects, int count) {
    if (count < 1 || count > kMaxGestureClasses) return false;
    uint8_t blob[4 + 2 * kMaxGestureClasses] = {0x4d, 0x57, 2, static_cast<uint8_t>(count)};
    memcpy(blob + 4, actions, static_cast<size_t>(count));
    memcpy(blob + 4 + count, effects, static_cast<size_t>(count));
    const size_t total = static_cast<size_t>(4 + 2 * count);
    return storage.putBytes(gesture_model_key(), blob, total) == total;
}
} // namespace

void gesture_bindings_init() {
    const int count = activeCount();
    memset(state.actions, -1, sizeof(state.actions));
    for (int i = 0; i < count; ++i) state.actions[i] = static_cast<int8_t>(gesture_model_default_action(i));
    memset(state.effects, -1, sizeof(state.effects));
    state.revision = 1;
    saveMutex = xSemaphoreCreateMutex();
    state.writable = saveMutex && storage.begin("wand-map3", false);
    if (!state.writable || count < 1) return;
    // New configuration is one atomic blob; the previous namespace is kept for rollback.
    if (load(storage, gesture_model_key(), count, false)) return;
    if (prefix(storage, false)) return;
    if (previousStorage.begin("wand-map2", true) &&
        (load(previousStorage, gesture_model_key(), count, false) || prefix(previousStorage, false))) return;
    if (!legacyStorage.begin("wand-map", true)) return;
    if (!load(legacyStorage, gesture_model_key(), count, true)) prefix(legacyStorage, true);
}

GestureBindingState gesture_bindings_state() {
    portENTER_CRITICAL(&stateMux);
    GestureBindingState copy = state;
    portEXIT_CRITICAL(&stateMux);
    return copy;
}

int gesture_binding_action(int id) {
    if (id < 0 || id >= activeCount()) return -1;
    auto current = gesture_bindings_state();
    return current.actions[id];
}

BindingSave gesture_bindings_save(const int8_t actions[kMaxGestureClasses],
                                  const int8_t effects[kMaxGestureClasses],
                                  uint32_t expectedRevision) {
    const int count = activeCount();
    if (!validActions(actions, count) || !validEffects(effects, count)) return BindingSave::Invalid;
    if (!saveMutex || xSemaphoreTake(saveMutex, pdMS_TO_TICKS(100)) != pdTRUE) return BindingSave::StorageError;
    auto current = gesture_bindings_state();
    BindingSave result = BindingSave::Saved;
    if (expectedRevision != current.revision)
        result = BindingSave::Conflict;
    else if (!current.writable)
        result = BindingSave::StorageError;
    else if (memcmp(current.actions, actions, static_cast<size_t>(count)) ||
             memcmp(current.effects, effects, static_cast<size_t>(count))) {
        if (!persistLocked(actions, effects, count)) {
            result = BindingSave::StorageError;
        } else {
            portENTER_CRITICAL(&stateMux);
            memcpy(state.actions, actions, static_cast<size_t>(count));
            memcpy(state.effects, effects, static_cast<size_t>(count));
            ++state.revision;
            portEXIT_CRITICAL(&stateMux);
        }
    }
    xSemaphoreGive(saveMutex);
    return result;
}

BindingSave gesture_bindings_save(const int8_t actions[kMaxGestureClasses], uint32_t revision) {
    auto current = gesture_bindings_state();
    return gesture_bindings_save(actions, current.effects, revision);
}

bool gesture_bindings_parse(const char *command, int8_t actions[kMaxGestureClasses], uint32_t &revision) {
    return parse(command, actions, nullptr, revision, false);
}

bool gesture_bindings_parse(const char *command,
                            int8_t actions[kMaxGestureClasses],
                            int8_t effects[kMaxGestureClasses],
                            uint32_t &revision) {
    return parse(command, actions, effects, revision, true);
}

void gesture_bindings_on_create(int index) {
    if (index < 0 || index >= kMaxGestureClasses) return;
    if (!saveMutex || xSemaphoreTake(saveMutex, pdMS_TO_TICKS(200)) != pdTRUE) return;
    portENTER_CRITICAL(&stateMux);
    state.actions[index] = -1;
    state.effects[index] = -1;
    ++state.revision;
    GestureBindingState snapshot = state;
    portEXIT_CRITICAL(&stateMux);
    if (snapshot.writable) persistLocked(snapshot.actions, snapshot.effects, activeCount());
    xSemaphoreGive(saveMutex);
}

void gesture_bindings_on_delete(int index) {
    if (index < 0 || index >= kMaxGestureClasses) return;
    if (!saveMutex || xSemaphoreTake(saveMutex, pdMS_TO_TICKS(200)) != pdTRUE) return;
    portENTER_CRITICAL(&stateMux);
    for (int i = index; i + 1 < kMaxGestureClasses; ++i) {
        state.actions[i] = state.actions[i + 1];
        state.effects[i] = state.effects[i + 1];
    }
    state.actions[kMaxGestureClasses - 1] = -1;
    state.effects[kMaxGestureClasses - 1] = -1;
    ++state.revision;
    GestureBindingState snapshot = state;
    portEXIT_CRITICAL(&stateMux);
    if (snapshot.writable) persistLocked(snapshot.actions, snapshot.effects, activeCount());
    xSemaphoreGive(saveMutex);
}

void gesture_bindings_on_reset() {
    if (!saveMutex || xSemaphoreTake(saveMutex, pdMS_TO_TICKS(200)) != pdTRUE) return;
    const int count = activeCount();
    portENTER_CRITICAL(&stateMux);
    memset(state.actions, -1, sizeof(state.actions));
    for (int i = 0; i < count; ++i) state.actions[i] = static_cast<int8_t>(gesture_model_default_action(i));
    memset(state.effects, -1, sizeof(state.effects));
    ++state.revision;
    GestureBindingState snapshot = state;
    portEXIT_CRITICAL(&stateMux);
    if (snapshot.writable) persistLocked(snapshot.actions, snapshot.effects, count);
    xSemaphoreGive(saveMutex);
}
