#include "gesture_inference.h"
#include "GestureStore.h"
#include "ModelStore.h"
#include "gesture_buffer.h"
#include "HAL/HAL.h"
#include "Service/AP_Web.h"
#include "Service/DualPrint.h"
#include "Service/EventBus.h"
#include "Service/GestureBindings.h"
#include <Arduino.h>
#include <atomic>
#include <string.h>

TaskHandle_t inference_task_handle = NULL;

namespace {

struct LearnSession {
    bool active = false;
    bool pending = false;
    bool appendMode = false;
    uint8_t gestureIdx = 0;
    uint8_t capturedCount = 0;
    uint8_t maxCapture = 0;
    bool hasConflict = false;
    uint8_t conflictGesture = 0;
    float conflictScore = -1.0f;
    uint32_t deadlineMs = 0;
    uint8_t capturedSigs[GestureEngine::kMaxSamplesPerGesture][GestureEngine::kSignatureLen]{};
};

SemaphoreHandle_t stateMutex = nullptr;
std::atomic<bool> engineReady{false};
std::atomic<GestureResultCallback> resultCallback{nullptr};
std::atomic<GestureLearnCallback> learnCallback{nullptr};

LearnSession session{};
GestureEngine::MatchResult lastMatch{};

void clearSessionLocked() {
    memset(&session, 0, sizeof(session));
    session.conflictScore = -1.0f;
}

GestureLearnState buildLearnStateLocked(uint32_t now) {
    GestureLearnState st{};
    st.active = session.active;
    st.pending = session.pending;
    st.appendMode = session.appendMode;
    st.gestureIdx = session.gestureIdx;
    st.capturedCount = session.capturedCount;
    st.maxCapture = session.maxCapture;
    st.hasConflict = session.hasConflict;
    st.conflictGesture = session.conflictGesture;
    st.conflictScore = session.conflictScore;
    if (session.active) {
        const int32_t rem = static_cast<int32_t>(session.deadlineMs - now);
        st.remainingMs = (rem > 0) ? static_cast<uint32_t>(rem) : 0;
    }
    if (session.capturedCount > 0) {
        memcpy(st.lastSig,
               session.capturedSigs[session.capturedCount - 1],
               GestureEngine::kSignatureLen);
    }
    return st;
}

bool checkLearnTimeoutLocked(uint32_t now, GestureLearnState &outState) {
    if (session.active && static_cast<int32_t>(now - session.deadlineMs) >= 0) {
        clearSessionLocked();
        outState = buildLearnStateLocked(now);
        return true;
    }
    return false;
}

void notifyLearnState(const GestureLearnState &st) {
    auto cb = learnCallback.load();
    if (cb) cb(st);
}

bool isLearnActiveQuick() {
    if (!stateMutex || xSemaphoreTake(stateMutex, portMAX_DELAY) != pdTRUE) return false;
    const uint32_t now = millis();
    GestureLearnState timedOutState{};
    const bool expired = checkLearnTimeoutLocked(now, timedOutState);
    const bool active = session.active;
    xSemaphoreGive(stateMutex);
    if (expired) {
        DualSerial.println("[Gesture] Learning timed out (30s)");
        notifyLearnState(timedOutState);
    }
    return active;
}

void handleLearnCapture(const uint8_t sig[GestureEngine::kSignatureLen]) {
    uint8_t targetIdx = 0;
    bool stillActive = false;

    if (!stateMutex || xSemaphoreTake(stateMutex, portMAX_DELAY) != pdTRUE) return;
    const uint32_t now = millis();
    GestureLearnState expiredState{};
    if (checkLearnTimeoutLocked(now, expiredState)) {
        xSemaphoreGive(stateMutex);
        DualSerial.println("[Gesture] Learning timed out (30s)");
        notifyLearnState(expiredState);
        return;
    }
    stillActive = session.active;
    targetIdx = session.gestureIdx;
    xSemaphoreGive(stateMutex);

    if (!stillActive) return;

    // Check conflict outside stateMutex to preserve strict lock ordering (never hold stateMutex -> storeMutex).
    uint8_t conflictGesture = 0;
    float conflictScore = -1.0f;
    const bool hasConflict =
        GestureStore::checkTemplateConflict(targetIdx, sig, conflictGesture, conflictScore);

    GestureLearnState snapshot{};
    bool captured = false;
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE) {
        if (session.active && session.gestureIdx == targetIdx) {
            if (session.capturedCount < session.maxCapture &&
                session.capturedCount < GestureEngine::kMaxSamplesPerGesture) {
                memcpy(session.capturedSigs[session.capturedCount], sig, GestureEngine::kSignatureLen);
                ++session.capturedCount;
            } else if (session.capturedCount > 0) {
                // Re-wave after reaching maxCapture replaces the latest captured sample.
                memcpy(session.capturedSigs[session.capturedCount - 1], sig, GestureEngine::kSignatureLen);
            }
            session.pending = session.capturedCount > 0;
            session.hasConflict = hasConflict;
            session.conflictGesture = conflictGesture;
            session.conflictScore = conflictScore;
            session.deadlineMs = millis() + kGestureLearnTimeoutMs;
            snapshot = buildLearnStateLocked(millis());
            captured = true;
        }
        xSemaphoreGive(stateMutex);
    }

    if (!captured) return;

    if (snapshot.hasConflict) {
        DualSerial.printf("[Gesture] Learn #%u captured %u/%u (CONFLICT with #%u \"%s\" %.1f%%)\n",
                          snapshot.gestureIdx,
                          snapshot.capturedCount,
                          snapshot.maxCapture,
                          snapshot.conflictGesture,
                          GestureStore::label(snapshot.conflictGesture),
                          snapshot.conflictScore);
    } else {
        DualSerial.printf("[Gesture] Learn #%u captured %u/%u (max other=%.1f%%)\n",
                          snapshot.gestureIdx,
                          snapshot.capturedCount,
                          snapshot.maxCapture,
                          snapshot.conflictScore);
    }
    notifyLearnState(snapshot);
}

void handleRecognition(const GestureEngine::MatchResult &result, uint32_t generation) {
    if (!result.hasCandidate) return;
    const int gestureId = static_cast<int>(result.gestureIdx);
    if (gestureId < 0 || gestureId >= gesture_model_count()) return;

    const auto config = gesture_bindings_state();
    const int action = config.actions[gestureId];
    const int effect = config.effects[gestureId];

    auto cb = resultCallback.load();
    if (cb) {
        cb(result, action, effect);
    } else {
        ap_web_gesture_result(gestureId, result.score / 100.0f, result.matched, action, effect);
    }

    if (result.matched) {
        EventBus::publish(EVENT_GESTURE_TRIGGER, action, effect, generation);
    }
}

void inference_task(void *pvParameters) {
    (void)pvParameters;
    g_gesture_buffer.inference_task = xTaskGetCurrentTaskHandle();

    while (1) {
        const TickType_t waitTicks = isLearnActiveQuick() ? pdMS_TO_TICKS(500) : portMAX_DELAY;
        ulTaskNotifyTake(pdTRUE, waitTicks);

        // Re-check timeout on periodic wakeup during active learning.
        (void)isLearnActiveQuick();

        GestureEngine::Sample2D samples[GestureEngine::kRingCapacity];
        size_t sampleCount = 0;
        uint32_t generation = 0;

        while (acquireGestureSamples(reinterpret_cast<float *>(samples),
                                     GestureEngine::kRingCapacity,
                                     sampleCount,
                                     generation)) {
            if (ModelStore::busy() || HAL::ICM42670P_getDataMux() != 2) continue;

            const int64_t startUs = esp_timer_get_time();
            uint8_t sig[GestureEngine::kSignatureLen];
            if (!GestureEngine::extractSignature(samples, sampleCount, sig)) {
                DualSerial.println("[Gesture] Movement too short");
                continue;
            }

            if (isLearnActiveQuick()) {
                handleLearnCapture(sig);
                continue;
            }

            const GestureEngine::MatchResult result = GestureStore::match(sig);
            const float elapsedMs = static_cast<float>(esp_timer_get_time() - startUs) / 1000.0f;

            if (stateMutex && xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE) {
                lastMatch = result;
                xSemaphoreGive(stateMutex);
            }

            DualSerial.printf("[Gesture] C:%u(%s) S:%.1f 2nd:%u(%.1f) M:%.1f OK:%d R:%u T:%.2fms\n",
                              result.gestureIdx,
                              GestureStore::label(result.gestureIdx),
                              result.score,
                              result.secondGestureIdx,
                              result.secondBestScore,
                              result.margin,
                              result.matched ? 1 : 0,
                              static_cast<unsigned>(result.rejectReason),
                              elapsedMs);

            if (gestureBufferCurrent(generation) &&
                HAL::ICM42670P_getDataMux() == 2 &&
                !ModelStore::busy()) {
                handleRecognition(result, generation);
            }
        }
    }
}

} // namespace

void inference_init() {
    if (engineReady.load()) return;
    initGestureBuffer();
    if (!stateMutex) {
        stateMutex = xSemaphoreCreateMutex();
        if (!stateMutex) {
            DualSerial.println("[Gesture] State mutex creation failed");
            return;
        }
    }
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE) {
        clearSessionLocked();
        lastMatch = GestureEngine::MatchResult{};
        xSemaphoreGive(stateMutex);
    }
    GestureStore::init();
    engineReady.store(true);
    DualSerial.printf("[Gesture] V7 template engine ready (%u gestures, DTW band=%d)\n",
                      static_cast<unsigned>(GestureStore::count()),
                      GestureEngine::kDtwBand);
}

void inference_start() {
    if (inference_task_handle != NULL) {
        DualSerial.println("[Gesture] Task already running");
        return;
    }
    if (!engineReady.load() || !g_gesture_buffer.mutex) {
        DualSerial.println("[Gesture] Not initialized");
        return;
    }

    xTaskCreatePinnedToCore(
        inference_task,
        "Inference",
        8192,
        NULL,
        1,
        &inference_task_handle,
        1);
}

bool inference_ready() {
    return engineReady.load() && inference_task_handle != NULL && gestureBufferReady();
}

bool gesture_learn_start(uint8_t gestureIdx, bool appendMode) {
    if (!engineReady.load() || !stateMutex) return false;

    GestureEngine::GestureEntry entry{};
    if (!GestureStore::getEntry(gestureIdx, entry)) return false;

    uint8_t maxCapture = static_cast<uint8_t>(GestureEngine::kMaxSamplesPerGesture);
    if (appendMode) {
        if (entry.sampleCount >= GestureEngine::kMaxSamplesPerGesture) return false;
        maxCapture = static_cast<uint8_t>(GestureEngine::kMaxSamplesPerGesture - entry.sampleCount);
    }

    resetGestureBuffer();

    GestureLearnState snapshot{};
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) != pdTRUE) return false;
    clearSessionLocked();
    session.active = true;
    session.pending = false;
    session.appendMode = appendMode;
    session.gestureIdx = gestureIdx;
    session.capturedCount = 0;
    session.maxCapture = maxCapture;
    session.deadlineMs = millis() + kGestureLearnTimeoutMs;
    snapshot = buildLearnStateLocked(millis());
    xSemaphoreGive(stateMutex);

    if (inference_task_handle) xTaskNotifyGive(inference_task_handle);
    DualSerial.printf("[Gesture] Learn started for #%u \"%s\" (%s, max %u samples, 30s timeout)\n",
                      gestureIdx,
                      entry.name,
                      appendMode ? "append" : "replace",
                      maxCapture);
    notifyLearnState(snapshot);
    return true;
}

bool gesture_learn_confirm() {
    if (!engineReady.load() || !stateMutex) return false;

    uint8_t sigs[GestureEngine::kMaxSamplesPerGesture][GestureEngine::kSignatureLen]{};
    uint8_t targetIdx = 0;
    uint8_t capturedCount = 0;
    bool appendMode = false;

    if (xSemaphoreTake(stateMutex, portMAX_DELAY) != pdTRUE) return false;
    const uint32_t now = millis();
    GestureLearnState expiredState{};
    if (checkLearnTimeoutLocked(now, expiredState)) {
        xSemaphoreGive(stateMutex);
        notifyLearnState(expiredState);
        return false;
    }
    if (!session.active || !session.pending || session.capturedCount == 0) {
        xSemaphoreGive(stateMutex);
        return false;
    }
    targetIdx = session.gestureIdx;
    capturedCount = session.capturedCount;
    appendMode = session.appendMode;
    memcpy(sigs, session.capturedSigs, capturedCount * GestureEngine::kSignatureLen);
    xSemaphoreGive(stateMutex);

    if (!GestureStore::setSamples(targetIdx, sigs, capturedCount, appendMode)) {
        DualSerial.println("[Gesture] Failed to persist learned samples");
        return false;
    }

    GestureLearnState cleared{};
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE) {
        clearSessionLocked();
        cleared = buildLearnStateLocked(millis());
        xSemaphoreGive(stateMutex);
    }

    DualSerial.printf("[Gesture] Learn confirmed for #%u (%u samples saved)\n",
                      targetIdx,
                      capturedCount);
    notifyLearnState(cleared);
    return true;
}

bool gesture_learn_cancel() {
    if (!stateMutex) return false;
    GestureLearnState cleared{};
    bool wasActive = false;
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) != pdTRUE) return false;
    wasActive = session.active;
    clearSessionLocked();
    cleared = buildLearnStateLocked(millis());
    xSemaphoreGive(stateMutex);

    if (wasActive) {
        DualSerial.println("[Gesture] Learning cancelled");
        notifyLearnState(cleared);
    }
    return wasActive;
}

GestureLearnState gesture_learn_state() {
    GestureLearnState st{};
    if (!stateMutex || xSemaphoreTake(stateMutex, portMAX_DELAY) != pdTRUE) return st;
    const uint32_t now = millis();
    GestureLearnState expiredState{};
    const bool expired = checkLearnTimeoutLocked(now, expiredState);
    st = expired ? expiredState : buildLearnStateLocked(now);
    xSemaphoreGive(stateMutex);
    if (expired) {
        DualSerial.println("[Gesture] Learning timed out (30s)");
        notifyLearnState(st);
    }
    return st;
}

int gesture_create(const char *name) {
    return GestureStore::create(name);
}

bool gesture_delete(uint8_t idx) {
    gesture_learn_cancel();
    return GestureStore::remove(idx);
}

bool gesture_rename(uint8_t idx, const char *name) {
    return GestureStore::rename(idx, name);
}

bool gesture_delete_sample(uint8_t idx, uint8_t sampleIdx) {
    gesture_learn_cancel();
    return GestureStore::deleteSample(idx, sampleIdx);
}

bool gesture_reset_defaults() {
    gesture_learn_cancel();
    return GestureStore::resetDefaults();
}

bool gesture_set_thresholds(float acceptThreshold, float marginThreshold) {
    return GestureStore::setThresholds(acceptThreshold, marginThreshold);
}

float gesture_accept_threshold() {
    return GestureStore::acceptThreshold();
}

float gesture_margin_threshold() {
    return GestureStore::marginThreshold();
}

GestureEngine::MatchResult gesture_last_match() {
    GestureEngine::MatchResult copy{};
    if (!stateMutex || xSemaphoreTake(stateMutex, portMAX_DELAY) != pdTRUE) return copy;
    copy = lastMatch;
    xSemaphoreGive(stateMutex);
    return copy;
}

void gesture_set_result_callback(GestureResultCallback cb) {
    resultCallback.store(cb);
}

void gesture_set_learn_callback(GestureLearnCallback cb) {
    learnCallback.store(cb);
}
