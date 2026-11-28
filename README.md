# pervasivedisplays_epd

这是一个基于 `ESP32-S3` 驱动 Pervasive Displays 电子纸屏的适配与示例工程。

`741CS086` 已有点亮记录；新增名义 12 寸 `E2B98JS0B5` 的驱动与诊断示例。当前实物使用实测旧版 A8 协议，烧录及接线见 [12 寸屏适配说明](docs/E2B98JS0B5_ESP32S3.md)。

## Seeed XIAO ESP32S3 点亮 12 寸屏

`b98_bwr_xiao_esp32s3` 使用 InkSight 7.5 寸和 5.83 寸 XIAO ESP32S3 环境共用的接线。连接驱动板后，在仓库根目录运行以下命令。[接线表](docs/E2B98JS0B5_ESP32S3.md#seeed-xiao-esp32s3-接线与点亮)

```powershell
pio run -e b98_bwr_xiao_esp32s3 -t upload
pio device monitor -e b98_bwr_xiao_esp32s3 -b 115200
```

上电自动全刷一张 `960×768` 黑白红测试卡，预计约需 48 秒。串口发送 `s` 可检查左黑右红，发送 `a` 可播放图库。

## ESP32-S3 DevKitC 实测记录

2026-11-27 已实机点亮完整 `960×768` 黑白红图像，用户照片确认半屏重复已解决。默认环境是 `b98_bwr_uart`：A8 协议，先广播第一半屏，再把主片选拉高写入另一半屏；沿用原有接线，使用 CH343 / COM8、16 MB Flash，不依赖 PSRAM。默认固件已烧入，每次全刷约 48 秒，详见 [实机调试记录](docs/bringup-2026-11-27.md)。

已加入 [8 页官方风格图库](docs/B98_GALLERY.md)：总览、字体、几何、色板、方向、像素、官方 12 寸位图及电子价签。上电自动播放一轮，到第 8 页停止；串口仍可用 `1`–`8` 选页，`n/p` 翻页，`a` 重播一轮，`q` 停止；原来的 `t/s/w/k/r` 测试命令继续可用。

在仓库根目录烧录当前 12 寸屏：

```powershell
pio run -e b98_bwr_uart -t upload --upload-port COM8
pio device monitor --port COM8 -b 115200
```

本仓库以 Pervasive Displays 的 legacy 库 `PDLS_EXT3_Basic_Global` 为基础，结合当前硬件接线，完成了：

- `ESP32-S3` 适配
- `741CS086` 屏幕点亮
- 最小点亮与诊断示例
- 官方 `Common` 示例合集移植

## 项目内容

仓库主要包含以下部分：

- [src](./src)：上游 `PDLS_EXT3_Basic_Global` 库源码
- [examples/Common](./examples/Common)：库原始自带的官方 `Common` 示例
- [examples/ESP32S3/EPD_741CS086_ESP32S3](./examples/ESP32S3/EPD_741CS086_ESP32S3)：`ESP32-S3 + 741CS086` 最小点亮与诊断示例
- [examples/ESP32S3/Official_Showcase_ESP32S3_741CS086](./examples/ESP32S3/Official_Showcase_ESP32S3_741CS086)：将官方 `Common` 示例整理后的 `ESP32-S3` 展示示例
- [examples/ESP32S3/EPD_E2B98JS0B5_ESP32S3](./examples/ESP32S3/EPD_E2B98JS0B5_ESP32S3)：12 寸 8 页图库、测试卡、半屏及纯色测试，默认使用当前实物已验证的 A8 / 从片选常选中方式
- [examples/ESP32S3/EPD_B98_OTP_ESP32S3](./examples/ESP32S3/EPD_B98_OTP_ESP32S3)：不启动升压和刷新的只读 OTP 诊断
- [platformio.ini](./platformio.ini)：12 寸及原有 7.4 寸示例的编译配置
- [tools/test_native.py](./tools/test_native.py)：无需硬件的 SPI 数据模拟验证

## 硬件说明

### 主控

- `ESP32-S3`

### 屏幕

- `Pervasive Displays 741CS086`
- 在本工程中按 `eScreen_EPD_741_CS_08` 使用
- 黑白屏
- 分辨率 `480 x 800`
- 使用普通全刷模式

### 驱动板接线

当前工程按下面这组引脚连接：

| 驱动板引脚 | ESP32-S3 引脚 | 说明 |
| --- | --- | --- |
| `GND` | `GND` | 电源地 |
| `3.3V` | `3V3` | 只能接 `3.3V` |
| `SCL` | `GPIO12` | SPI `SCK` |
| `SDI` | `GPIO11` | SPI `MOSI` |
| `RES` | `GPIO8` | 屏幕复位 |
| `D/C` | `GPIO7` | 命令/数据选择 |
| `CS` | `GPIO10` | 屏幕片选 |
| `BUSY` | `GPIO6` | 忙状态引脚 |

补充说明：

- 当前示例不需要连接 `MISO`
- 工程里将 `flashCS` 和 `flashCSS` 设为 `NOT_CONNECTED`
- 上述接线直接写在 `ESP32-S3` 示例代码中

## 示例说明

### 1. 最小点亮与诊断示例

文件位置：

- [examples/ESP32S3/EPD_741CS086_ESP32S3/EPD_741CS086_ESP32S3.ino](./examples/ESP32S3/EPD_741CS086_ESP32S3/EPD_741CS086_ESP32S3.ino)

用途：

- 验证 `741CS086` 是否正常点亮
- 验证 `ESP32-S3` 接线是否正确
- 输出屏幕基础信息
- 对屏幕边缘异常进行诊断

当前诊断流程包括：

- 启动信息页
- 整屏纯白页
- 整屏纯黑页
- 边框诊断页
- 棋盘格诊断页

建议优先使用这个示例进行硬件验证和问题排查。

### 2. 官方 Common 示例合集

文件位置：

- [examples/ESP32S3/Official_Showcase_ESP32S3_741CS086/Official_Showcase_ESP32S3_741CS086.ino](./examples/ESP32S3/Official_Showcase_ESP32S3_741CS086/Official_Showcase_ESP32S3_741CS086.ino)

用途：

- 将上游官方 `Common` 示例迁移到 `ESP32-S3 + 741CS086`
- 在一个示例中轮播展示常用功能

当前合集包含：

- `WhoAmI`
- `Text`
- `Fonts`
- `Colours`
- `Forms`
- `Orientation`
- `Persistent`
- `Speed`

## 741CS086 屏幕说明

### 型号理解

本工程将 `741CS086` 按如下方式使用：

- `7.41"` 尺寸
- `C` film
- `08` driver
- 对应库中的 `eScreen_EPD_741_CS_08`

### 刷新能力

结合当前使用的官方 legacy 库和 Pervasive Displays 文档，本工程中的 `741CS086` 按以下能力处理：

- 支持普通全刷
- 不按嵌入式快刷屏处理
- 不按局刷屏处理

如果目标是快刷或真正意义上的局部刷新，通常需要使用 `P` 或 `K` 系列屏，而不是当前这个基于 `PDLS_EXT3_Basic_Global` 的 `C` film 配置。

## 当前已知现象

测试中发现，屏幕顶部和左侧可能会出现固定窄条带，并且在执行白屏刷新后仍然存在。

目前这个现象更应优先怀疑为：

- 屏幕与驱动参数匹配问题
- 波形配置问题
- 通用驱动小板与官方 `EXT3` 板时序差异

而不是单纯的 demo 绘图问题，因为：

- 它在 `clear + flush` 后依然存在
- 与具体哪个 demo 页面无关
- 位置固定在物理边缘附近

可通过最小诊断示例对以下场景进行观察：

- 纯白
- 纯黑
- 边框
- 棋盘格

如果这些页面中条带始终固定存在，则更可能是底层刷新配置问题，而不是上层绘图问题。

## 目录结构

```text
pervasivedisplays_epd/
├─ examples/
│  ├─ Common/
│  └─ ESP32S3/
│     ├─ EPD_B98_OTP_ESP32S3/
│     ├─ EPD_E2B98JS0B5_ESP32S3/
│     ├─ EPD_741CS086_ESP32S3/
│     └─ Official_Showcase_ESP32S3_741CS086/
├─ docs/
├─ img/
├─ src/
├─ tests/
├─ tools/
├─ library.properties
├─ platformio.ini
├─ LICENSE
└─ README.md
```

## 上游库来源

本仓库基于以下上游项目整理与修改：

- `PDLS_EXT3_Basic_Global`
- GitHub：https://github.com/rei-vilo/PDLS_EXT3_Basic_Global

官方参考资料：

- Pervasive Displays User Guide：https://pdls.pervasivedisplays.com/userguide/index.html
- Pervasive Displays Knowledge Base：https://docs.pervasivedisplays.com/knowledge/index.html
- Arduino Libraries 页面：https://www.arduinolibraries.info/libraries/pdls_ext3_basic_global

## 说明

本仓库不是上游项目的原样镜像，而是在其基础上加入了本地适配内容，包括：

- `ESP32-S3` 接线适配
- `741CS086` 点亮与屏参映射
- 合集示例整理
- 屏幕诊断页面
- 12 寸 BWR 驱动、当前接线下的两个半屏分别写入及 OTP 诊断
- SPI 模拟测试及多示例编译配置

## 许可证

请同时参考：

- [LICENSE](./LICENSE)
- 上游源码头部附带的版权与许可声明

