#pragma once
#include <Arduino.h>
#include "GestureTuning.h"

// 缓冲区配置
constexpr int kWindowSize = 100; // 模型输入长度
constexpr int kNumFeatures = 2;  // 特征数
constexpr int kGestureHistorySize = kWindowSize + GestureTuning::kMaxEndSamples - GestureTuning::defaults.endSamples;

// 修改后的缓冲区结构
struct GestureBuffer
{
    float history_buffer[kGestureHistorySize][kNumFeatures];
    int write_idx;                                   // 下一个写入的位置
    int total_samples;                               // 总采样数，用于判断是否填满过100个点
    uint32_t generation;
    bool data_ready;                                 // 推理数据是否准备就绪

    // 专供推理任务读取的线性缓冲区（100个点连续排列）
    float inference_data[kWindowSize][kNumFeatures];

    SemaphoreHandle_t mutex;     // 保护缓冲区访问
    TaskHandle_t inference_task; // 推理任务句柄，用于通知
};

extern GestureBuffer g_gesture_buffer;

// 初始化缓冲区
void initGestureBuffer();

// 添加一个采样点，由 en 决定是否触发推理
void addSample(float arg1, float arg2, bool en, int endSamples = GestureTuning::defaults.endSamples);

// 获取准备好的缓冲区（推理任务调用）
// 返回 true 表示有数据，buffer_out 指向连续的 100 个点数据
uint32_t resetGestureBuffer();
bool acquireBuffer(float *out,uint32_t &generation);
bool gestureBufferCurrent(uint32_t generation);
bool gestureBufferReady();
