#include "ModelStore.h"
#include "GestureStore.h"
#include "GestureTemplate.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

namespace {
constexpr const char *kProfileKey = "v7-templates";
constexpr const char *kProfileTitle = "板端手势模板引擎 7.0";
constexpr const char *kActiveHash = "on-device-dtw-v7";
constexpr const char *kRetiredMsg = "7.0 已升级为板端录制手势模板，不再需要上传 .wandmodel 文件";
} // namespace

int gesture_model_count() {
    return static_cast<int>(GestureStore::count());
}

const char *gesture_model_label(int index) {
    return GestureStore::label(index);
}

const char *gesture_model_key() {
    return kProfileKey;
}

const char *gesture_model_title() {
    return kProfileTitle;
}

int gesture_model_default_action(int index) {
    (void)index;
    return -1;
}

int gesture_model_fallback_count() {
    return 0;
}

const char *gesture_model_fallback_key(int index) {
    (void)index;
    return "";
}

int gesture_model_fallback_size(int index) {
    (void)index;
    return 0;
}

namespace ModelStore {

uint8_t *allocate(size_t size) {
    (void)size;
    return nullptr;
}

void init() {
    GestureStore::init();
}

void use_builtin() {
    GestureStore::resetDefaults();
}

uint32_t contract() {
    return kGestureContract;
}

GestureDecisionPolicy decision_policy() {
    return {GestureStore::acceptThreshold(), GestureStore::marginThreshold(), false};
}

const char *active_hash() {
    return kActiveHash;
}

bool from_storage() {
    return GestureStore::storageReady();
}

bool busy() {
    return GestureStore::busy();
}

Status status() {
    Status s{};
    s.busy = GestureStore::busy();
    s.storage = GestureStore::storageReady();
    s.ticket = 0;
    s.percent = 0;
    strlcpy(s.phase, "idle", sizeof(s.phase));
    strlcpy(s.message, kRetiredMsg, sizeof(s.message));
    s.nextHash[0] = '\0';
    return s;
}

bool reserve(void *owner, uint32_t &ticket) {
    (void)owner;
    ticket = 0;
    return false;
}

void cancel(void *owner) {
    (void)owner;
}

bool submit(void *owner, uint8_t *payload, size_t size) {
    (void)owner;
    (void)payload;
    (void)size;
    return false;
}

bool validate(const uint8_t *data, size_t size, char *error, size_t capacity, bool runModel) {
    (void)data;
    (void)size;
    (void)runModel;
    if (error && capacity > 0) {
        strlcpy(error, kRetiredMsg, capacity);
    }
    return false;
}

} // namespace ModelStore
