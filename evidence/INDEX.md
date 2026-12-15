# SdCard 工程验收索引

> 新会话先读本文件，再按链接点读验收卡；历史结论以磁盘证据为准。工程已在本轮初始化本地 Git 仓库（无远端操作）。

## 状态总表

| 日期 | 编号 | 仓库/分支/Commit | 目标 | 结论 | 卡片链接 |
|---|---|---|---|---|---|
| 2026-12-15 | SD-T1 | 本地 `main`，基线提交 `73200cb`（原 SD-T1 结论形成时未入 Git） | SdCard 软 SPI + FatFs 基线轻量验收 | Debug/Release 构建 0 warning；前序 ST-Link/OpenOCD 3 项通过；实体屏显与物理 KEY1 待人工核实；exFAT/LFN 去留已在本轮定为关闭 | [验收报告](SD-T1_softspi_acceptance/验收卡.md) |
| 2026-12-15 | SD-T2 | 本地 `main`，代码/证据提交 `21b8a63` | 硬件 SDIO 4-bit + DMA2 接入、KEY1 切页/测速、FatFs 裁剪与软 SPI 对比 | 四套构建 0 warning；SDIO 12 MHz Debug 调试器实测初始化/4-bit 挂载/文件校验/测速全 PASS（写 2254、读 4399 KB/s，64 KB）；软 SPI 基线 49/55 KB/s；实体屏显与物理 KEY1 待人工核实；卡当前处于模式锁定，SDIO 需断电重启后再验 | [验收卡](SD-T2_sdio_vs_softspi/验收卡.md) |

## 当前冻结参数与命令

- 双后端编译期切换：`SD_USE_SDIO` 默认 ON（SDIO 4-bit + DMA2），`-DSD_USE_SDIO=OFF` 回退软 SPI；`SD_SDIO_CLK_DIV` 默认 2（12 MHz），0 为 24 MHz。
- SDIO：PC8~PC11=D0~D3、PC12=CLK、PD2=CMD（AF12，全部内部上拉）；初始化 400 kHz，数据默认 12 MHz；DMA2 Stream3(Ch4) 读 / Stream6(Ch4) 写；`PFCTRL` + FIFO FULL + INCR4；写以 DATAEND 收尾并轮询 DAT0 写忙。
- 软 SPI：SCK=PC12、MOSI=PD2、MISO=PC8、CS=PC11；DAT1/DAT2=PC9/PC10 上拉输入；初始化约 250 kHz。
- 时钟：`PLLQ=7` → PLL48CLK=48 MHz（已用 `PLLCFGR=0x27002a08` 核实）。
- 构建：`cmake --build build/Debug --clean-first` / `cmake --build build/Release --clean-first`（SDIO）；软 SPI 另配置 `-B build/spi_Debug` / `build/spi_Release` 并加 `-DSD_USE_SDIO=OFF`。
- 当前基线资源（链接器口径）：SDIO Debug Flash 47,492 B / RAM 15,952 B，Release 27,272 B / 15,960 B；软 SPI Debug 44,988 B / 15,408 B，Release 26,716 B / 15,408 B；四套均 0 warning / 0 error。
- FatFs：选项 A 已执行 —— `FF_FS_EXFAT=0`、`FF_USE_LFN=0`、`FF_CODE_PAGE=437`、`FF_USE_MKFS=1`；Release Flash 从 SD-T1 基线 90,504 B 降到 26,716~27,272 B。
- 测速/观测接口：`g_sd_bench_report`（magic `0x53444232`）+ `g_sd_bench_request`（1=基础、2=测速、3=格式化）；触发只写 RAM 标志 + resume，禁止 `gdb call`。

## 永久红线

- 严禁未获本轮明确指令执行 `git push` 或任何远端操作；当前仓库无远端。
- TF 卡座直连 3V3 无供电开关：SPI↔SDIO **不能热切**，必须断电重启/拔插 TF 卡；不得为了切换模式去改硬件。
- 严禁在 GDB halt 状态下 `call` 带延时/写卡函数；调试结束必须 `monitor resume`/正常复位。
- 调试器 RAM 观测不等于物理屏显/物理按键/格式化验证；结果必须分行标注并附证据路径。
- 长按 KEY1 是唯一格式化入口（~1000 ms），绝不允许自动格式化；格式化链路未获人工确认前不主动执行。

## 未闭环与待决策

- 待人工核实：SDIO 断电重启后基础页与测速页实体显示；物理 KEY1 短按切页、双击重跑当前页、长按格式化 FAT32 后自动测试通过。
- 当前板上为 SDIO Debug（12 MHz）固件，但卡在最后一次软 SPI 复测后未断电，SDIO 初始化当前失败（`sd_init_res=1`）；断电重启/拔插 TF 卡一次即可恢复，无需重烧。
- 24 MHz 变体已用含临时插桩的 Debug 构建实测通过（写 2501、读 7193 KB/s）；如改默认需重做最终 12 MHz 同等的四套回归。
- 已知小项：基础测试快照的 `bus_width/clock_hz` 在初始化前填为 0（测速快照正确）；待后续顺手修。
- 下一阶段建议：人工确认上述物理项后，再决定是否清掉 24 MHz 选项/默认切换、以及补一个模式切换自动提示（如开机检测 SPI 模式卡给出提示）。
