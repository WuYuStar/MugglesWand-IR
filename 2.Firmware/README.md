# 魔杖固件

这里包含魔杖本体、红外配件、预编译发布镜像与原项目执行器的固件资料。修改源码时使用 PlatformIO。

## 当前发布版本

| 版本 | 定位 | 目录 | 说明 |
| --- | --- | --- | --- |
| **6.5.0** | **稳定版** | [releases/6.5.0](releases/6.5.0/README.md) | 合并原项目 `v2.1/dev` 稳定性与姿态对齐修复、HA 16 场景与电池/RSSI 诊断、HA 与红外多信道共存、双 IMU 自动识别与 35～45 灯珠数配置，兼容 `.wandmodel` 电脑端模型训练 |
| **7.0.0** | **开发版** | [releases/7.0.0](releases/7.0.0/README.md) | 借鉴原作者 `zou-shui` 的 3.0（Pre-release）版本设计思路：移除 TFLite 改用板端 99 字节方向角模板 + 窄带 Sakoe-Chiba DTW + Margin 保护 + 78% 冲突预警 + LittleFS 32 手势存储 + 网页 2D 轨迹预览，新增 8 种 V3 魔法灯效（共 33 种），保留 6.5.0 红外、HA 与硬件兼容能力 |
| **ir-c3-6.5.0** | **配套红外固件** | [releases/ir-c3-6.5.0](releases/ir-c3-6.5.0/README.md) | ESP32-C3 红外配件固件，支持 1～13 动态信道自动扫描锁定与 NVS 记忆，与魔杖 6.5.0 / 7.0.0 及 Home Assistant 多信道共存 |

## 目录结构

| 目录 | 用途 |
| --- | --- |
| [MugglesWand-src](MugglesWand-src/) | ESP32-S3 魔杖固件源码（当前为 7.0.0） |
| [IRLearner-C3](IRLearner-C3/) | ESP32-C3 红外学习与重放配件源码 |
| [releases/6.5.0](releases/6.5.0/) | 魔杖 6.5.0 稳定版（OTA 应用、整包工厂镜像、三 BIN 首刷包） |
| [releases/7.0.0](releases/7.0.0/) | 魔杖 7.0.0 开发版（OTA 应用、整包工厂镜像、三 BIN 首刷包） |
| [releases/ir-c3-6.5.0](releases/ir-c3-6.5.0/) | ESP32-C3 6.5.0 多信道红外配件固件（应用镜像与三 BIN 首刷包） |
| [releases/6.4](releases/6.4/) | 6.4 历史稳定版（另见 [交付成果/01-魔杖固件](../交付成果/01-魔杖固件/README.md)） |
| [releases/6.4.1](releases/6.4.1/) | 历史归档构建 |
| [release-ir-espnow](release-ir-espnow/) | 早期 C3 应用镜像与魔杖 6.3-rc1 基线 |
| `EspNow_Slave-src` | 原项目的 ESP-NOW 舵机开关灯执行器源码 |
| `MugglesWand-firmware` | 原项目留下的预编译固件 |

魔杖网页中的「设备 → 系统升级」可上传匹配的 `-app.bin` 魔杖应用固件（6.5.0 与 7.0.0 共用 `min_spiffs.csv` 分区布局，支持直接 OTA 切换）。空白魔杖或新 C3 首次烧录需写入引导程序、分区表与应用，按对应目录或 [红外配件教程](../交付成果/03-红外配件/README.md) 操作。
