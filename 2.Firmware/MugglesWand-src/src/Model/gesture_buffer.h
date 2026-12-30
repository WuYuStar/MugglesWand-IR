#pragma once
#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

// Buffer configuration
constexpr int kWindowSize = 100;     // Legacy snapshot window length (kept for compatibility)
constexpr int kRingWindowSize = 200; // 200-sample @ 100 Hz = 2.0 s ring buffer for V7 gesture engine
constexpr int kNumFeatures = 2;      // (valid_gx, valid_gz)
constexpr int kMinTriggerSamples = 8;

struct GestureBuffer
{
    float history_buffer[kRingWindowSize][kNumFeatures]; // 200-sample rolling ring buffer
    int write_idx;                                       // Next write index [0..kRingWindowSize-1]
    int total_samples;                                   // Valid samples accumulated [0..kRingWindowSize]
    uint32_t generation;
    bool data_ready;                                     // Snapshot ready for inference task

    // Chronological snapshot captured when trigger fires
    float inference_data[kRingWindowSize][kNumFeatures];
    int snapshot_samples;

    SemaphoreHandle_t mutex;     // Protects buffer access
    TaskHandle_t inference_task; // Inference task handle notified on trigger
};

extern GestureBuffer g_gesture_buffer;

// Initialize buffer mutex and clear history
void initGestureBuffer();

// Push one (valid_gx, valid_gz) sample; trigger=true snapshots history and wakes inference task
void addSample(float arg1, float arg2, bool en);

// Clear buffer and increment generation counter (invalidates stale queued recognition results)
uint32_t resetGestureBuffer();

// Acquire up to maxSamples chronological (gx, gz) pairs into out (size >= maxSamples * 2 floats)
bool acquireGestureSamples(float *out, size_t maxSamples, size_t &outCount, uint32_t &generation);

// Legacy overload: copies latest kWindowSize (100) samples (200 floats) into out
bool acquireBuffer(float *out, uint32_t &generation);

bool gestureBufferCurrent(uint32_t generation);
bool gestureBufferReady();
