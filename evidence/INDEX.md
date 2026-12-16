# SdCard 工程验收索引

> 新会话先读本文件，再按链接点读验收卡；历史结论以磁盘证据为准。工程为本地 Git 仓库（无远端操作）。

## 状态总表

| 日期 | 编号 | 仓库/分支/Commit | 目标 | 结论 | 卡片链接 |
|---|---|---|---|---|---|
| 2026-12-15 | SD-T1 | 本地 `main`，基线提交 `73200cb`（原 SD-T1 结论形成时未入 Git） | SdCard 软 SPI + FatFs 基线轻量验收 | Debug/Release 构建 0 warning；前序 ST-Link/OpenOCD 3 项通过；实体屏显与物理 KEY1 待人工核实；exFAT/LFN 去留已在本轮定为关闭 | [验收报告](SD-T1_softspi_acceptance/验收卡.md) |
| 2026-12-15 | SD-T2 | 本地 `main`，代码/证据提交 `21b8a63` | 硬件 SDIO 4-bit + DMA2 接入、KEY1 切页/测速、FatFs 裁剪与软 SPI 对比 | 四套构建 0 warning；SDIO 12 MHz Debug 调试器实测初始化/4-bit 挂载/文件校验/测速全 PASS（写 2254、读 4399 KB/s，64 KB）；软 SPI 基线 49/55 KB/s；实体屏显与物理 KEY1 待人工核实；卡当前处于模式锁定，SDIO 需断电重启后再验 | [验收卡](SD-T2_sdio_vs_softspi/验收卡.md) |
| 2026-12-16 | SD-T3 | 本地 `main`，代码/原始证据提交 `dfc0c86`（卡片/INDEX 随后提交） | Release 无插桩 12/24 MHz 3 轮实测、代码质检、README 与 V1.0 归档收口 | 12 MHz 3 轮写 2,241/读 4,496 KB/s、24 MHz 3 轮写 2,384/读 7,439 KB/s，全部 PASS；修复 `-Os` SDIO 写时序（DTEN 丢失）；默认切 24 MHz；六套构建 0 warning；`-Wextra` 无诊断、栈远低于 8 KB；实体两页显示正常；物理 KEY1 双击重跑体感异常待定位 | [验收卡](SD-T3_release_and_archive/验收卡.md) |

## 当前冻结参数与命令

- 双后端编译期切换：`SD_USE_SDIO` 默认 ON（SDIO 4-bit + DMA2），`-DSD_USE_SDIO=OFF` 回退软 SPI；**`SD_SDIO_CLK_DIV` 默认 0（24 MHz）**，`-DSD_SDIO_CLK_DIV=2` 回退 12 MHz。
- SDIO：PC8~PC11=D0~D3、PC12=CLK、PD2=CMD（AF12，全部内部上拉）；初始化 400 kHz，数据默认 24 MHz；DMA2 Stream3(Ch4) 读 / Stream6(Ch4) 写；`PFCTRL` + FIFO FULL + INCR4；写以 DATAEND 收尾并轮询 DAT0 写忙。
- SDIO 写时序冻结：**写路径在 CMD24/25 命令阶段使能 DMA Stream，命令 R1 成功后再单次写 `DCTRL = DMAEN|DTEN`**；不得回退为“使能 DMA 后立刻连写 DCTRL(DMAEN)、DCTRL(DTEN)”（`-Os` 实测会丢 DTEN 导致写超时）。
- 软 SPI：SCK=PC12、MOSI=PD2、MISO=PC8、CS=PC11；DAT1/DAT2=PC9/PC10 上拉输入；初始化约 250 kHz。
- 时钟：`PLLQ=7` → PLL48CLK=48 MHz（已用 `PLLCFGR=0x27002a08` 核实）。
- 构建：默认 `cmake -S . -B build/Release -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Release` 后 `cmake --build build/Release --clean-first`；12 MHz 用 `build/sdio12_Release` 加 `-DSD_SDIO_CLK_DIV=2`；软 SPI 用 `-DSD_USE_SDIO=OFF` 配 `build/spi_Release` / `build/spi_Debug`。
- 最终资源基线（链接器口径，最终源码，全部 0 warning/0 error）：SDIO Release 默认 24 MHz 27,256 B / 15,960 B，12 MHz 27,260 B / 15,960 B，Soft-SPI Release 26,716 B / 15,408 B；SDIO Debug（24 MHz）47,480 B / 15,952 B，Soft-SPI Debug 44,988 B / 15,408 B。
- FatFs：`FF_FS_EXFAT=0`、`FF_USE_LFN=0`、`FF_CODE_PAGE=437`、`FF_USE_MKFS=1`。
- 测速/观测接口：`g_sd_bench_report`（144 B，magic `0x53444232`）+ `g_sd_bench_request`（4 B；1=基础、2=测速、3=格式化）+ `g_sd_last_init_status`（4 B）；触发只写 RAM 标志 + resume，禁止 `gdb call`。

## 永久红线

- 严禁未获本轮明确指令执行 `git push` 或任何远端操作；当前仓库无远端。
- TF 卡座直连 3V3 无供电开关：SPI↔SDIO **不能热切**，必须断电重启/拔插 TF 卡；不得为了切换模式去改硬件。
- 严禁在 GDB halt 状态下 `call` 带延时/写卡函数；调试结束必须 `monitor resume`/正常复位；避免在 SDIO 初始化/传输中途 halt。
- 调试器 RAM 观测不等于物理屏显/物理按键/格式化验证；结果必须分行标注并附证据路径。
- 长按 KEY1 是唯一格式化入口（~1000 ms），绝不允许自动格式化；格式化链路未获人工确认前不主动执行。

## 未闭环与待决策

- 当前板上为 **Release SDIO 支持、默认 24 MHz 最终固件**，TF 卡处于 SD 模式，已 resume 运行（sha256 `c5fa2631…` 与最终源码默认 Release 一致）；如需回退 12 MHz 重烧 `build/sdio12_Release/SdCard.elf` 即可（无需断电，卡保持 SD 模式）。
- 物理人工基线：断电重启后 ST7789 两页显示正常（用户提供）；KEY1 短按切页、长按格式化 FAT32 后自动续测用户已执行且无异常报告；**双击重跑用户反馈“效果感觉和单击一样”**，尚未定位（需区分 300 ms 双击窗口/两次 SINGLE 与事件未产生；建议抓 `key_events`/`run_count`/`bench_run_count`）。
- Soft-SPI Release 本轮只编译未烧录（1.0 归档约束）；其速率仍引用 SD-T2 Debug 基线（写 49、读 55 KB/s）。如确需实测软 SPI Release，必须最后执行并在之后断电重启恢复 SDIO。
- 24 MHz 仅做 3 轮 64 KB 与 3 次复位基础测试，未做长时间/多卡 soak；换卡/换线异常时回退 `SD_SDIO_CLK_DIV=2`。
- 已知小项：基础测试快照 `bus_width/clock_hz` 仍为 0（SD-T2 遗留，测速快照正确）；`sdio_xfer_checked()` 未校验多块 `sector + count` 越界（FatFs 当前路径不触发），建议后续加固。
