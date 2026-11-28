# E2B98JS0B5 / ESP32-S3 适配与验证

## Seeed XIAO ESP32S3 接线与点亮

使用 InkSight 的 `epd_75_xiao_esp32s3` 与 `epd_583_xiao_esp32s3` 共用的 `BOARD_PROFILE_XIAO_ESP32S3` 接线。将屏幕排线接入带升压电路的 B98 驱动板。该固件使用 A8 / G2.1 协议，适用于从片选保持低电平的转接板。

| 驱动板标识 | XIAO 接线 |
| --- | --- |
| SCL / SCK | D8 / GPIO7 |
| SDI / SDA | D10 / GPIO9，双向 SDIO，用于读取 OTP |
| CS / CSB | D7 / GPIO44，主片选 |
| D/C | GPIO10 |
| RES / RST | GPIO38 |
| BUSY | D3 / GPIO4，低电平忙 |
| 3.3V | 3V3 |
| GND | GND |

GPIO10 和 GPIO38 通过支持这两个信号的底板或对应引出点连接。XIAO 的 D10 排针对应 GPIO9，接 SDIO。D9（MISO）留空。[Seeed 官方引脚图](https://wiki.seeedstudio.com/cn/xiao_esp32s3_getting_started/)

XIAO 环境使用板载 8 MB Flash、PSRAM 和原生 USB CDC。USB 接入后，在仓库根目录运行以下命令。

```powershell
pio run -e b98_bwr_xiao_esp32s3 -t upload
pio device monitor -e b98_bwr_xiao_esp32s3 -b 115200
```

烧录和串口监视使用 XIAO 当前的 COM 口。需要手动指定时先运行 `pio device list`，再给烧录命令添加 `--upload-port` 或给监视命令添加 `--port`。

如果 PowerShell 找不到 `pio`，可用 `& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe"` 替代命令中的 `pio`。

上电通过 OTP 检查后自动刷一张 `960×768` 黑白红测试卡。实机串口记录了两次一致的 A8 OTP 读数，并在 `47,607 ms` 后报告 `Refresh sequence completed`。可发送 `t` 重刷测试卡，或发送 `s` 检查两半屏。若需要独立读取 OTP，可烧录 `b98_otp_xiao_esp32s3`。

`b98_bwr_xiao_esp32s3` 为 EE04 启用了 `EPD_EE04_BATTERY`。测试卡显示刷新前测得的 `VBAT`，串口发送 `v` 可查看实时电压，发送 `t` 可更新测试卡。固件用 GPIO6 开启采样，等待 10 ms，在 GPIO1 读取板载分压后关闭采样。[EE04 原理图](https://files.seeedstudio.com/wiki/Epaper/EE04/XIAO_ePaper_Display_Board_EE04_SCH_V1.2.pdf)

EE04 有三个用户键和一个硬件复位键。用户键可在八张演示图之间循环。[Seeed 按键说明](https://wiki.seeedstudio.com/epaper_ee04/#buttons)

| EE04 按键 | GPIO | 短按动作 |
| --- | --- | --- |
| KEY0 | GPIO2 | 上一张演示图 |
| KEY1 | GPIO3 | 下一张演示图，从测试卡进入第 1 张 |
| KEY2 | GPIO5 | 返回三色测试卡，重新采样 `VBAT` |

每次翻页执行一次全刷，约需 48 秒。刷新期间只保留最后一次按键，当前页面刷完后执行。

## DevKitC 实测状态

`b98_bwr_uart` 已在 16 MB ESP32-S3 + CH343 / COM8 上通过实机完整图像验证，使用旧版 A8 / G2.1 协议。用户确认黑／红半屏诊断成功，并提供完整 `960×768` 三色图照片，标题仅出现一次，原先的半屏重复已解决。[实机记录](bringup-2026-11-27.md)

整屏缓冲为 `960×768`，黑、红图层各 `92,160` 字节，共 `184,320` 字节（180 KiB）。DevKitC 使用内部堆分配。SPI 写入为 2 MHz，串口为 115200。

实物的 A8 OTP 返回稳定的 A5 头和两个相同的 80 字节读数，单控制器窗口为 `480×768`，每个半屏颜色图层 `46,080` 字节。早期直接广播一份半屏图像会在两边重复显示。

当前默认使用 `EPD_PanelInterface::SlaveAlwaysSelected`：主片选低时先上传第一半屏，此时两个控制器都收到它；随后主片选拉高，再上传第二半屏，只更新仍被选中的控制器。用户已确认黑／红两半屏能独立显示，因此此写入方式适用于当前接线。实际从片选的电压及转接板走线尚未直接测量。

协议入口采用 `eScreen_EPD_B98_FS_08`，表示实测 A8 协议配置，不是重新认定屏幕背面的型号。初始化、温度、升压与关电使用面板自身 OTP 和官方旧版 BWR 流程。

库中仍保留独立双片选的 `Automatic` 接口，以及 `480×768` 单窗口的 `SingleCS` 接口。日常编译配置已精简为当前实机显示、OTP 诊断和原有 7.4 寸示例；原有 7.4 寸接口默认值保持 `Automatic`。

## DevKitC 侧接线

连接到具备完整升压电路的屏幕驱动板，沿用原 7.4 寸工程的 GPIO：

| 驱动板标识 | ESP32-S3 | 用途 |
| --- | --- | --- |
| GND | GND | 共地 |
| 3.3V | 3V3 | 供电及 3.3V 逻辑 |
| SCL | GPIO12 | SPI SCK |
| SDI / SDA | GPIO11 | SPI MOSI，同时用于 OTP 的双向 SDIO |
| RES | GPIO8 | RESET，低有效 |
| D/C | GPIO7 | 命令 / 数据 |
| CS | GPIO10 | 片选，低有效 |
| BUSY | GPIO6 | 低电平忙，高电平就绪 |

当前配置的 `panelCSS`、外部存储器片选及可选电源控制均为 `NOT_CONNECTED`。OTP 数据由 GPIO11 双向 SDIO 返回，无单独 MISO。此表对应当前实物的 MCU 到转接板连接。

这张表是 MCU 到驱动板的接线，并不是对实物 24 pin 排线每一针的重新定义。官方 Rev.02 通用图将 12 寸列为 G3，给出 L1=47 µH、R1=0 Ω、C1=4.7 µF、C2=0.47 µF，并另外注明多尺寸通用电路采用其默认规格。应按实际驱动板和面板版本核对，不能仅凭尺寸替换元件或假定任意通用板均兼容。

## Arduino IDE 烧录

1. 将本工程作为 Arduino 库使用，确保编译时引用的是本仓库的 `src`，而不是另一份旧库。仓库根目录新增了 `library.properties`，版本为 `8.2.1`；新点亮示例也会检查库版本。
2. 打开 `examples/ESP32S3/EPD_E2B98JS0B5_ESP32S3/EPD_E2B98JS0B5_ESP32S3.ino`。
3. 当前 CH343 开发板选择 ESP32-S3、Flash 16 MB、PSRAM Disabled、`USB CDC On Boot: Disabled`，串口选择 COM8。
4. 将 `AMBIENT_TEMPERATURE_C` 设置为实际环境温度，默认 25°C；J 系列按 0–40°C 普通全刷处理。
5. 烧录，串口设为 `115200`。打开串口后按复位，可查看完整初始化及 OTP 日志。

示例默认 `EPD_B98_LEGACY8=1`、`EPD_B98_SINGLE_CS=0`、`EPD_B98_SLAVE_ALWAYS_SELECTED=1`，与 PlatformIO 默认环境相同。上电读取两次 OTP，通过一致性检查后自动从第 1 页播放到第 8 页并停止，期间仍可使用串口指定页面或停止。现有 8 种官方风格图案与预览见 [图库说明](B98_GALLERY.md)。

| 串口字符 | 测试内容 |
| --- | --- |
| `1`–`8` | 选择图库页面：总览、字体、几何、色板、方向、像素、官方位图、价签 |
| `n` / `p` | 下一页 / 上一页 |
| `a` / `q` | 演示一轮 / 当前刷新结束后停止 |
| `t` / `0` | 原三色测试卡、边框及跨中线色块 |
| `s` | 左半黑色、右半红色，便于发现半屏缺失及重复 |
| `w` | 整屏白色 |
| `k` | 整屏黑色 |
| `r` | 整屏红色 |
| `?` | 帮助 |

每次选页执行一次全刷，`a` 按顺序演示 8 页并自动结束。等串口报告完成后再发送下一条；轮播可用 `q` 在当前刷新结束后停止。各页使用普通全刷，约需 48 秒。

## PlatformIO

在仓库根目录运行：

```powershell
pio run -e b98_bwr_uart
pio run -e b98_bwr_uart -t upload --upload-port COM8
pio device monitor --port COM8 -b 115200
```

本机 `pio` 不在 PATH 时，可用 `& 'C:\Users\12275\.platformio\penv\Scripts\platformio.exe'` 替代命令中的 `pio`。默认环境已经设置为 `b98_bwr_uart`。

| 环境 | 用途 |
| --- | --- |
| `b98_bwr_xiao_esp32s3` | InkSight 7.5 寸和 5.83 寸 XIAO 接线、原生 USB、8 MB Flash，上电刷一张完整三色测试卡 |
| `b98_otp_xiao_esp32s3` | 同一 XIAO 接线的 OTP 和 GPIO 诊断 |
| `b98_bwr_uart` | DevKitC 接线、CH343/UART、16 MB Flash、A8 协议，上电播放图库 |
| `b98_otp_uart` | CH343 接入方式的诊断，包含旧版 A8 回读及 GPIO 输入检查 |
| `741_bw` | 原有 741CS086 最小诊断示例 |
| `741_showcase` | 原有 741CS086 官方示例合集 |

`esp32-s3-devkitc-1` 板型描述可能显示默认 8 MB；两个 12 寸环境明确覆盖为 16 MB Flash 和 `default_16MB.csv` 分区，并关闭原生 USB CDC，日志输出到 CH343。原 7.4 寸环境保留其原有设置。

纯黑和黑／红分区测试使用默认固件的串口命令 `k`、`s`，无需单独的启动环境。未实测的 B9、独立双片选、OPI PSRAM 参考环境，以及重复的原生 USB OTP 环境已从 `platformio.ini` 删除。

## 库中如何选择接口

```cpp
// 当前实物已通过黑／红半屏诊断；myBoard.panelCSS 为 NOT_CONNECTED。
Screen_EPD_EXT3 screen(eScreen_EPD_B98_FS_08, myBoard, 2000000,
                      EPD_PanelInterface::SlaveAlwaysSelected);
screen.begin();
if (!screen.isReady()) {
    Serial.println(screen.lastError());
    return;
}
```

独立双片选接线使用 `EPD_B98_SINGLE_CS=0`、`EPD_B98_SLAVE_ALWAYS_SELECTED=0`、`EPD_B98_CSS=实际GPIO`，对应 `Automatic` 接口。当前常选中模式无需新增 GPIO9；其适用性来自本块实物的黑／红分区结果。

## 故障日志

| 日志或现象 | 下一步 |
| --- | --- |
| `B98 BUSY stayed LOW after reset` | 面板复位后未就绪。确认驱动板输入为 3.3V 且共地，核对 XIAO D3→BUSY、GPIO38→RST 和 FPC 接触方向 |
| `OTP is all 00/FF` | 检查供电、FPC 方向、CS、RESET、SDIO 回读及引脚映射 |
| `OTP reads differ` | 检查 SDIO 回读和连接稳定性；不应继续使用不稳定参数刷新 |
| `legacy 480x768 half-panel window` | 检查是否误选 B9 单 CS 参考配置；当前实物使用 `b98_bwr_uart` 的 A8 协议与两个半屏分别写入 |
| `BUSY stayed LOW for 120 s` | 核对 BUSY 极性、供电和驱动板；断电重启后再试 |
| `Frame-buffer allocation failed` | 检查可用连续内存及 PSRAM 是否正确启用 |
| 两份相同的 `768×480` 测试图 | 检查 `EPD_B98_SINGLE_CS=0`、`EPD_B98_SLAVE_ALWAYS_SELECTED=1`，使用更新后的 `b98_bwr_uart` |
| 其他接线下只有半屏或无图像 | 保留 OTP 日志，核实实际转接板片选连接及其对应接口模式 |

大屏错误通过 `isReady()` / `lastError()` 返回；发生通信错误后停止后续刷新。若需要单独检查接口，运行 `b98_otp_uart` 或 `EPD_B98_OTP_ESP32S3.ino`，它会测试 BUSY、B9 及旧版 A8 回读，不启动升压或刷新。

## 本机验证

运行 `python tools/test_native.py`（需要 g++）可验证生产驱动生成的 SPI 数据。测试覆盖两个完整颜色图层、主从半屏排列、跨中线及字节边界的像素、BWR 关电顺序、温度参数、PSRAM 分配失败后的内部堆回退、内存不足、异常 OTP、单 CS 误用已知半屏窗口、刷新前后的 BUSY 超时及 BUSY 延迟拉低。测试使用合成参数和当前实物的只读 OTP 记录，在模拟 SPI 上执行；实机参数在每次启动时从屏幕读取。

传输模拟也覆盖复位后 BUSY 持续为低、实测 A8 OTP、两片独立 CS，以及从片选固定低时先广播后覆盖从屏的图像排列。DevKitC 上的完整三色测试卡已由用户照片确认，刷新耗时 `47,732 ms`。后续 8 页图库已编译、烧录并完成总览及官方位图刷新流程；用户已确认第 7 页官方位图完整、黑白红颜色正常，全部 8 页的布局与导航另经过本机检查，详见 [图库记录](B98_GALLERY.md)。工具链为 Espressif32 6.11.0 / Arduino-ESP32 2.0.17。这些实机结果对应当时的 DevKitC 与转接板接线。

## 参考与选择依据

- [官方通用驱动电路 Rev.02](https://www.pervasivedisplays.com/wp-content/uploads/2025/10/EPD-driving-circuit-of-Pervasive-Displays-rev.02.pdf)，PDF 第 4 页为通用电路，第 6 页为双 FPC 大屏电路。
- [E2B98JS0B5 厂商规格书，DigiKey 镜像](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/3954/E2B98JS0B5_Rev01_7-21-21.pdf)，Rev.01 / 2021-07-21，第 10 页为外形图，第 17–20 页为主从 FPC 针脚与参考电路。已下载并检查外形图及参考电路。
- [型号专用三色应用说明](https://www.pervasivedisplays.com/wp-content/uploads/2020/05/ApplicationNote_EPD1200_Spectra_with_IST7136_shortFPC_210325.pdf)，Rev.02 / 2021-03-25，官方站当前直连可能返回 404，公开索引仍可读取；已核对其中独立主从片选、图像字节数、OTP 参数地址及 SPI 速率要求。
- [官方 Legacy 大屏 SPI 协议](https://docs.pervasivedisplays.com/knowledge/Archives/Hardware/Screens/large-epds/spi-protocol.html) 与 [刷新流程](https://docs.pervasivedisplays.com/knowledge/Archives/Hardware/Screens/large-epds/update-procedure.html)，用于核对 BWR 参数及刷新 / 关电流程。
- [官方 Wide Large 页面](https://docs.pervasivedisplays.com/knowledge/Hardware/epd-usage/Screens/Wide_Large/index.html) 同时展示单、双 FPC；这是 K 系列黑白屏资料，仅用来说明 FPC 数量和控制器拓扑不能直接等同。
- [Pervasive_Wide_Large](https://github.com/PervasiveDisplays/Pervasive_Wide_Large) 支持 K 系列宽温黑白屏，不作为本次 J 系列三色驱动。
- [EPD_Driver_GU_large](https://github.com/PervasiveDisplays/EPD_Driver_GU_large) 保留旧 BW/BWR 大屏全刷；本工程已有 `PDLS_EXT3_Basic_Global` 的 B98 J 系列底层，故在原工程中扩展，无需并列引入另一套冲突的 `pins_t` / 屏参定义。
