# 魔杖固件 7.0.0

本版本基于 `6.5.0` 升级，**借鉴了原项目作者 `zou-shui` 的 3.0（Pre-release）版本设计思路**（免电脑训练的板端 99 字节方向角/切线角模板匹配、LittleFS 本地存储以及全新魔法灯效体系），并在此基础上进行了针对性增强：**窄带 Sakoe-Chiba DTW（`band=8`）**、**次优手势分差 Margin 保护**、**78% 录制撞车预警**，同时完整保留 `6.5.0` 的 **ESP32-C3 多信道红外配件（32 槽位）**、**Home Assistant 16 场景与 MQTT 诊断实体**、**ICM-42670-P / ICM-42607-P 双传感器自动识别**与 **35～45 动态灯珠数调节**。适用于 ESP32-S3-FH4R2 魔杖，保持 `min_spiffs.csv` 分区布局兼容 6.5.0 OTA 升级。

> 致谢：板端免训练手势模板匹配架构、默认 13 组手势模板思路及多款新增魔法灯效创意均借鉴自原项目作者 [`zou-shui`](https://github.com/zou-shui/MugglesWand) 的 3.0（Pre-release）版本。

| 文件 | 用途 |
| --- | --- |
| [MugglesWand-7.0.0-app.bin](MugglesWand-7.0.0-app.bin) | 已有魔杖通过网页「设备 → 系统升级」OTA 更新（偏移 `0x10000`） |
| [MugglesWand-7.0.0-factory.bin](MugglesWand-7.0.0-factory.bin) | 空白主板从 `0x0` 首次完整烧录。写到已有设备会覆盖配置区 |
| [first-flash/](first-flash/) | 空白主板三 BIN 首刷包（`0x0 / 0x8000 / 0x10000`，逐字节重组与 `factory.bin` 一致） |

[SHA-256 校验值](SHA256SUMS.txt) · [配套 C3 红外配件 6.5.0 固件](../ir-c3-6.5.0/) · [6.5.0 版本](../6.5.0/)

## 相对 6.5.0 的核心升级

### 1. 板端免训练手势识别引擎（移除 TFLite）
- **99 字节切线角轨迹特征**：基于 200 帧环形缓冲区，经有效运动段裁剪、梯形积分、等弧长 100 点重采样与 99 字节量化切线角编码，抗挥杖快慢与大小变化。
- **Sakoe-Chiba 窄带 DTW（`band=8`）**：支持局部变速容错，栈占用 `< 1 KB`、单次匹配 `< 1 ms`。
- **次优手势分差保护（Margin）**：同时追踪最优与次优手势分数，仅当 `bestScore >= acceptThreshold`（默认 80，可调 50～98）且 `bestScore - secondBestScore >= marginThreshold`（默认 5，可调 0～25）时触发，大幅降低相似手势串触发。
- **录制冲突检测**：录制样本时自动与库内其他手势比对，相似度 `>= 78%` 时实时预警。
- **LittleFS 原子存储（`MWGL` v2 + IEEE CRC32）**：挂载现有 `spiffs` 分区保存 `/gestures.bin`（经 `/gestures.tmp` 原子替换），支持最多 **32 个手势**、每手势 **1～3 份样本**、UTF-8 中文命名，内置 13 个默认模板并支持一键恢复。
- **显著释放系统资源**：相对 6.5.0，RAM 从 `41.7% (136,696 B)` 降至 `27.7% (90,896 B)`（减少 **45,800 B / -33.5%**），Flash 从 `78.6% (1,545,217 B)` 降至 `70.9% (1,393,337 B)`（减少 **151,880 B / -9.8%**）。

### 2. 新增 8 种 V3 魔法光效（总计 33 种预设）
保留全部原有灯效 ID（`-1`, `0`, `1..25`），新增 ID `26..33`（均适配 35～45 动态灯珠数）：
- `26` 回流（Reflow） · `27` 回波（Echo） · `28` 飞来咒（Accio） · `29` 光点（Dots）
- `30` 涟漪（Ripple） · `31` 虹光（Rainbow） · `32` 清水如泉（Aguamenti） · `33` 阿瓦达啃大瓜（Avada Kedavra）

### 3. 全新 100% 离线网页「手势录制与管理」与串口命令
- 网页新增 `#gesture-studio`：展示所有手势（最多 32 个）及基于 99 字节特征实时还原的 **2D 轨迹预览画布**，支持新增、录制/追加（1～3 下，30 秒超时自动退出）、确认保存、取消录制、删样本、改名、删除手势、恢复内置 13 手势、实时冲突预警横幅与灵敏度/分差滑块。
- 网页「挥杖练习」实时显示相似度、次优手势、分差及拦截原因（低于门槛 vs 分差不足）。
- 串口控制台新增 `gesture list`、`gesture learn <id> [append]`、`gesture confirm`、`gesture cancel`、`gesture reset`。
- **完整保留 6.5.0 全部功能**：ESP32-C3 32 槽位红外配对/学习/重放/命名与多信道共存、Home Assistant 16 场景与 MQTT 诊断实体、35～45 动态灯珠设置、ICM-42670-P/42607-P 兼容与休眠提示、BLE 鼠标/音量、POV 光绘、`/update` OTA、`debug crash` 与 `IPCTaskStackFix`。

## 验证状态

- **软件与镜像校验（全部通过）**：
  - ESP32-S3 正式发布编译 0 个项目源码告警，ELF 符号确认 `__wrap_panicHandler` 与 `__wrap_xTaskCreatePinnedToCore` 已链接，三 BIN 首刷包通过 `sha256sum -c` 与逐字节重组校验。
  - 原生 C++（ASan+UBSan，`-Wall -Wextra -Wpedantic -Werror`）独立验证通过：99 字节特征提取与短抖动过滤、窄带 DTW、次优 Margin 拦截、冲突检测、`MWGL` v2 + CRC32 篡改检测、全部 33 种灯效在 `{1, 35, 39, 45}` 灯珠长度下的越界防护、32 类手势绑定读写与迁移、`test_firmware_stability`（10/10）与 `test_home_assistant`（1/1）。
  - `WebPage.h` 脚本通过 `node --check`，零外部 URL，149 个静态 DOM ID 零重复，全部 HTTP/WebSocket 协议两端严格对齐。
- **实机验收（待完成）**：尚未在真实 ESP32-S3 魔杖硬件上完成板端挥杖录制、断电重启恢复、OTA 升级、ESP32-C3 红外及 Home Assistant 实机联调。
