#pragma once

bool sleep_prepare();
const char *sleep_wake_source();
void sleep_enter();          // 进入休眠模式，唤醒方式：按键 + IMU 运动唤醒
void shutdown_sleep_enter(); // 进入关机风味休眠模式，唤醒方式：仅按键唤醒
