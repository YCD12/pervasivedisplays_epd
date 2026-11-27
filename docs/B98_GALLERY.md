# 12 寸黑白红图库

继续使用 `platformio.ini` 的默认环境 `b98_bwr_uart`。烧录、复位或重新上电后，自动按 `1 → 8` 播放完整一轮，到第 8 页停止，无需串口输入。串口设为 **115200**，仍可发送一个字符指定页面。每页使用当前已实测的 A8 / G2.1 驱动执行一次全刷，约需 48 秒。

![8 页图案预览](images/b98-gallery.png)

## 页面

| 字符 | 页面 | 参考内容 |
| --- | --- | --- |
| `1` | 屏幕总览，大号数字与三色信息区 | 官方 `Common_WhoAmI` |
| `2` | 四档字库、英文数字、ASCII 字符表 | 官方 `Common_Fonts`、`Common_Text` |
| `3` | 矩形、三角形、圆、线束、线框立方体、嵌套框 | 官方 `Common_Forms` |
| `4` | 黑白红、灰、浅红、深红色板 | 官方 `Common_Colours` |
| `5` | 四个旋转方向及罗盘 | 官方 `Common_Orientation` |
| `6` | 单像素条纹、棋盘格、斜线和控制器中缝 | 像素与半屏寻址检查 |
| `7` | 官方 12 寸工具商品标签位图 | `EPD_Driver_GU_large` 的 `12.0` 示例素材，保留竖版排版 |
| `8` | 商品价签，大号价格、库存和示例条码 | 官方 `Common_Persistent` 与大屏商品标签布局 |

灰、浅红、深红使用黑白红像素组合生成。预览缩小时，单像素条纹和棋盘格会呈现均匀色块；可查看 `.pio/gallery-preview/page-6.png` 的原始像素。

## 导航与测试

| 字符 | 操作 |
| --- | --- |
| `n` / `p` | 下一页 / 上一页，首尾循环 |
| `a` | 从第 1 页开始演示一轮，到第 8 页结束 |
| `q` | 当前刷新完成后停止轮播，保留已显示图像 |
| `t` / `0` | 原来的完整 960×768 三色测试卡 |
| `s` | 左黑、右红的半屏测试 |
| `w` / `k` / `r` | 整屏白 / 黑 / 红 |
| `?` | 输出页面菜单 |

默认自动播放一轮，每次刷新完成后停留 8 秒，整轮约 7–8 分钟；结束后保留第 8 页。发送 `a` 可重新播放一轮。发送数字、翻页或纯色等手动绘图命令时，会结束自动播放并显示所选内容；`q` 只停止自动播放。刷新期间收到的串口命令在当前刷新结束后处理；若积累了多个有效命令，采用最后一个。回车、换行会被忽略，字母不区分大小写。

## 编译

```powershell
pio run -e b98_bwr_uart -t upload --upload-port COM8
pio device monitor --port COM8 -b 115200
```

未增加额外的 PlatformIO 环境，图库、测试卡、纯色和分区测试共用同一份固件。

## 源码与素材

- [B98Gallery.h](../examples/ESP32S3/EPD_E2B98JS0B5_ESP32S3/B98Gallery.h)：8 个绘图页面，每页绘制后由主程序统一刷新。
- [主示例](../examples/ESP32S3/EPD_E2B98JS0B5_ESP32S3/EPD_E2B98JS0B5_ESP32S3.ino)：串口菜单与有限轮播。
- [官方 Common 示例](../examples/Common)：字体、几何、色板、方向、静态页的参考。
- [Pervasive Displays 大屏示例](https://github.com/PervasiveDisplays/EPD_Driver_GU_large)：第 7 页来自本机该仓库 `examples/Demo_970/globalupdate_src/image_data/12.0/` 中的四份图层。

第 7 页已转换官方素材的有符号字节、像素位序和黑白极性，保存为 `B98OfficialImage.h` 中的 RLE 数据，占用 111,372 字节 Flash；直接绘制进现有 180 KiB 缓冲，不另分配整幅图像。生成文件记录四份来源文件的 SHA-256。

从本机官方仓库重新导入素材：

```powershell
python tools/import_b98_official.py ../EPD_Driver_GU_large
```

## 本机预览检查

```powershell
python tools/preview_b98_gallery.py
```

需要 g++ 和 Pillow。脚本在假串口和假 SPI 上执行真实示例，检查上电无串口输入即可按顺序播完 8 页、手动选页打断自动播放、换行、命令合并、首尾翻页、重播及停止命令；再从生产驱动最终写入的两半屏数据重建全部页面，输出到 `.pio/gallery-preview/`。该过程不访问硬件。官方位图还与独立解码的来源图逐像素比对，737,280 个像素全部一致。

## 本机烧录记录

2026-11-27，最初的手动图库版本 `b98_bwr_uart` 编译和烧录通过，应用二进制 455,776 字节，缓冲分配后空闲堆 187,652 字节，未启用 PSRAM。总览页及串口选择第 7 页后，均在 47,733 ms 完成刷新流程。用户随后明确确认第 7 页官方工具商品标签“完整，颜色正常”，该位图已通过实机目视验证。后续按用户要求，默认启动方式改为自动播放一轮；全部 8 页的布局检查使用上面的生产驱动像素预览。

- 最终构建/烧录日志：`.pio/gallery-final-upload.log`。
- 最终启动日志：`.pio/hardware/2026-11-27-gallery-final-boot.log`。
- 第 7 页串口选页日志：`.pio/hardware/2026-11-27-gallery-official.log`。
- 导航检查与 8 页渲染记录：`.pio/gallery-preview/checks.log`。

### 上电自动播放版本

自动播放版本已烧录并在实机完整运行一轮。烧录后未发送 UART 选页命令，日志按顺序记录第 1 至第 8 页，8 次刷新全部完成，随后输出 `Gallery pass completed`。每页刷新耗时 47.668–47.732 秒，页间停留 8 秒。

结束后发送 `?`，串口帮助正常响应；继续监听 12 秒，未出现额外刷新，确认停止在第 8 页。上电无输入完成一轮、手动选页接管、翻页、重播及停止的本机检查也全部通过。

- 烧录日志：`.pio/gallery-autostart-upload.log`。
- 完整一轮实机日志：`.pio/hardware/2026-11-27-gallery-autostart.log`。
- 停止后串口检查：`.pio/hardware/2026-11-27-gallery-autostart-idle.log`。
- 自动核对结果：`.pio/hardware/2026-11-27-gallery-autostart-audit.json`。
- 本机检查：`.pio/gallery-preview/autostart-checks.log`。
