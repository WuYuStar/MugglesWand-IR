#include "gesture_buffer.h"
#include <math.h>
#include <string.h>

GestureBuffer g_gesture_buffer{};

void initGestureBuffer() {
    if (!g_gesture_buffer.mutex) g_gesture_buffer.mutex = xSemaphoreCreateMutex();
    resetGestureBuffer();
}

uint32_t resetGestureBuffer() {
    if (!g_gesture_buffer.mutex) return 0;
    xSemaphoreTake(g_gesture_buffer.mutex, portMAX_DELAY);
    g_gesture_buffer.write_idx = 0;
    g_gesture_buffer.total_samples = 0;
    g_gesture_buffer.snapshot_samples = 0;
    g_gesture_buffer.data_ready = false;
    const uint32_t generation = ++g_gesture_buffer.generation;
    xSemaphoreGive(g_gesture_buffer.mutex);
    return generation;
}

void addSample(float x, float y, bool trigger) {
    if (!g_gesture_buffer.mutex || !isfinite(x) || !isfinite(y)) return;
    xSemaphoreTake(g_gesture_buffer.mutex, portMAX_DELAY);
    auto &b = g_gesture_buffer;
    b.history_buffer[b.write_idx][0] = x;
    b.history_buffer[b.write_idx][1] = y;
    b.write_idx = (b.write_idx + 1) % kRingWindowSize;
    if (b.total_samples < kRingWindowSize) ++b.total_samples;

    if (trigger && b.total_samples >= kMinTriggerSamples) {
        const int count = b.total_samples;
        const int start = (b.write_idx + kRingWindowSize - count) % kRingWindowSize;
        for (int i = 0; i < count; ++i) {
            const int src = (start + i) % kRingWindowSize;
            b.inference_data[i][0] = b.history_buffer[src][0];
            b.inference_data[i][1] = b.history_buffer[src][1];
        }
        b.snapshot_samples = count;
        b.data_ready = true;
        if (b.inference_task) xTaskNotifyGive(b.inference_task);
    }
    xSemaphoreGive(g_gesture_buffer.mutex);
}

bool acquireGestureSamples(float *out, size_t maxSamples, size_t &outCount, uint32_t &generation) {
    if (!g_gesture_buffer.mutex || !out || maxSamples == 0) return false;
    xSemaphoreTake(g_gesture_buffer.mutex, portMAX_DELAY);
    auto &b = g_gesture_buffer;
    const bool ready = b.data_ready && b.snapshot_samples > 0;
    if (ready) {
        const size_t total = static_cast<size_t>(b.snapshot_samples);
        const size_t count = (total < maxSamples) ? total : maxSamples;
        const size_t offset = total - count;
        memcpy(out, b.inference_data[offset], count * kNumFeatures * sizeof(float));
        outCount = count;
        generation = b.generation;
        b.data_ready = false;
    } else {
        outCount = 0;
    }
    xSemaphoreGive(g_gesture_buffer.mutex);
    return ready;
}

bool acquireBuffer(float *out, uint32_t &generation) {
    if (!g_gesture_buffer.mutex || !out) return false;
    size_t count = 0;
    if (!acquireGestureSamples(out, static_cast<size_t>(kWindowSize), count, generation)) {
        return false;
    }
    if (count < static_cast<size_t>(kWindowSize)) {
        memset(out + count * kNumFeatures,
               0,
               (static_cast<size_t>(kWindowSize) - count) * kNumFeatures * sizeof(float));
    }
    return true;
}

bool gestureBufferCurrent(uint32_t generation) {
    if (!g_gesture_buffer.mutex) return false;
    xSemaphoreTake(g_gesture_buffer.mutex, portMAX_DELAY);
    const bool current = (generation == g_gesture_buffer.generation);
    xSemaphoreGive(g_gesture_buffer.mutex);
    return current;
}

bool gestureBufferReady() {
    if (!g_gesture_buffer.mutex) return false;
    xSemaphoreTake(g_gesture_buffer.mutex, portMAX_DELAY);
    const bool ready = (g_gesture_buffer.total_samples >= kMinTriggerSamples);
    xSemaphoreGive(g_gesture_buffer.mutex);
    return ready;
}
