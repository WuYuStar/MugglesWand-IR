#pragma once
#include <stdint.h>
#include "GestureDefaultTemplates.h"

constexpr const char *kGestureProfileKey = "v7-templates";
constexpr const char *kGestureProfileTitle = "板端手势模板引擎 7.0";
constexpr int kGestureCount = static_cast<int>(GestureEngine::kGestureDefaultCount);
constexpr int8_t kDefaultGestureActions[kGestureCount] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};
struct GestureProfileFallback {
    const char *key;
    int count;
};
constexpr int kGestureFallbackCount = 0;
constexpr GestureProfileFallback kGestureFallbacks[] = {{"", 0}};
