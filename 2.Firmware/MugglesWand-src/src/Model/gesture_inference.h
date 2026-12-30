#pragma once
#include <stddef.h>
#include <stdint.h>
#include "GestureTemplate.h"

constexpr uint32_t kGestureLearnTimeoutMs = 30000;

struct GestureLearnState {
    bool active = false;
    bool pending = false;
    bool appendMode = false;
    uint8_t gestureIdx = 0;
    uint8_t capturedCount = 0;
    uint8_t maxCapture = 0;
    bool hasConflict = false;
    uint8_t conflictGesture = 0;
    float conflictScore = -1.0f;
    uint32_t remainingMs = 0;
    uint8_t lastSig[GestureEngine::kSignatureLen]{};
};

using GestureResultCallback = void (*)(const GestureEngine::MatchResult &result, int action, int effect);
using GestureLearnCallback = void (*)(const GestureLearnState &state);

void inference_init();
void inference_start();
bool inference_ready();

// On-device learning state machine (30s timeout)
bool gesture_learn_start(uint8_t gestureIdx, bool appendMode = false);
bool gesture_learn_confirm();
bool gesture_learn_cancel();
GestureLearnState gesture_learn_state();

// Gesture library CRUD & thresholds (persisted to LittleFS /gestures.bin)
int gesture_create(const char *name);
bool gesture_delete(uint8_t idx);
bool gesture_rename(uint8_t idx, const char *name);
bool gesture_delete_sample(uint8_t idx, uint8_t sampleIdx);
bool gesture_reset_defaults();
bool gesture_set_thresholds(float acceptThreshold, float marginThreshold);
float gesture_accept_threshold();
float gesture_margin_threshold();

// Latest recognition result snapshot & optional real-time WebSocket hooks
GestureEngine::MatchResult gesture_last_match();
void gesture_set_result_callback(GestureResultCallback cb);
void gesture_set_learn_callback(GestureLearnCallback cb);
