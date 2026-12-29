# 魔杖固件 6.5.0

基于 `6.4.2`，移植原项目 `zou-shui/MugglesWand-src` 的 `v2.1` 及 `dev` 稳定性与体验优化，同时解决 Home Assistant 与红外配件的信道冲突并修复红外网页端 Bug。适用于 ESP32-S3-FH4R2 魔杖，同一镜像自动识别 ICM-42670-P 和 ICM-42607-P。

| 文件 | 用途 |
| --- | --- |
| [MugglesWand-6.5.0-app.bin](MugglesWand-6.5.0-app.bin) | 已有魔杖通过网页「设备 → 系统升级」更新 |
| [MugglesWand-6.5.0-factory.bin](MugglesWand-6.5.0-factory.bin) | 空白主板从 `0x0` 首次烧录。写到已有设备会覆盖配置区 |
| [first-flash/](first-flash/) | 空白主板三 BIN 首刷包（`0x0 / 0x8000 / 0x10000`） |

[SHA-256 校验值](SHA256SUMS.txt) · [配套 C3 红外配件 6.5.0 固件](../ir-c3-6.5.0/) · [6.4 稳定版](../6.4/)

## 相对 6.4.2 的改动

### 1. 移植原项目 v2.1 / dev 修复与优化
- **启动初始姿态对齐**：启动或唤醒后等待连续 5 帧静止（约 50ms），直接用加速度计重力方向对齐四元数并清零积分项，消除开机后 1～3 秒手势识别不准的收敛期。
- **修复开机偶发重启（ipc0/ipc1 栈溢出）**：通过 `-Wl,--wrap=xTaskCreatePinnedToCore` 将预编译 SDK 的 `ipc0/ipc1` 栈从 1KB 扩大至 3KB，并新增隐藏调试命令 `debug crash` 输出 core dump 崩溃报告。
- **修复开机偶发 Brownout 掉电重启**：关机改为停止 IMU 与灯带后进入仅按键唤醒的 deep sleep（长按 5 秒仍可硬件强制断电），消除冷启动掉电反复重启问题。
- **IMU FIFO 水位中断优化**：改为 `>=` 阈值触发（`FIFO_CONFIG5_WM_GT_TH_EN`），避免漏脉冲后中断停滞。
- **Home Assistant 连接加速与诊断实体**：绕开 `WiFi.begin()` 擦除 DHCP 租约的行为，开机优先复用上次 IP（500ms 超时自动回退 DISCOVER）；新增 **Battery（电量）**、**Battery Voltage（电池电压）**、**Charging（充电状态）**、**WiFi RSSI（信号强度）** 四个诊断实体。

### 2. Home Assistant 与红外配件同时启用（多信道共存）
- **魔杖端**：解除「仅允许信道 1」的硬性限制，支持在当前合法 2.4GHz 信道（1～13）直接收发 ESP-NOW，并每 3 秒发送轻量心跳包 `0x45` 帮助 C3 锁定信道。
- **配套 C3 端**（见 [ir-c3-6.5.0](../ir-c3-6.5.0/)）：支持动态信道与 NVS 信道记忆；超过 8 秒未收到魔杖包时自动在信道 1～13 轮询，收到魔杖包后立即锁定并保存。无需修改家里路由器信道即可同时启用 Home Assistant 和红外配件。

### 3. 红外网页端 Bug 修复
- 修复点击红外信号卡片按钮后，3 秒刷新清空名称输入框并抢焦点的问题。
- 修复 C3 离线或刚打开网页时进入「手势设置」把已绑定的红外手势清成「不执行功能」的问题。
- 修复「设备信息」页在关闭无线通信后仍显示「已连接」的状态不同步问题。

## 验证状态

- **软件与镜像校验**：ESP32-S3 魔杖固件与 ESP32-C3 红外固件均已编译通过，三 BIN 拆包逐字节重组校验一致；`WebPage.h` 脚本通过 `node --check` 语法检查；`test_home_assistant`、`test_runtime_bindings`、`test_effect_dispatch` 全部通过。
- **实机验收（待完成）**：尚未在真实魔杖、ESP32-C3 与真实 Home Assistant 实例上完成实机联调与断电重放验收。
