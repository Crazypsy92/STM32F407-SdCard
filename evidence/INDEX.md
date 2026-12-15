# SdCard 工程验收索引

> 索引由本轮（SD-T1）补建；历史结论以磁盘证据为准。本工程当前不是 Git 仓库，未初始化 `.git`。

## 状态总表

| 日期 | 编号 | 仓库/分支/Commit | 目标 | 结论 | 卡片链接 |
|---|---|---|---|---|---|
| 2026-12-15 | SD-T1 | 无（未初始化 .git） | SdCard 软 SPI + FatFs 基线轻量验收 | Debug/Release 构建 0 warning；ST-Link/OpenOCD 前序验证 3 项通过；实体屏显与物理 KEY1 待人工核实；exFAT 去留待定 | [验收报告](SD-T1_softspi_acceptance/验收卡.md) |

## 当前冻结参数与命令

- 软 SPI：SCK=PC12、MOSI=PD2、MISO=PC8、CS=PC11；DAT1/DAT2=PC9/PC10 上拉输入；初始化约 250 kHz（半周期 2 µs）。
- 构建：`cmake --build build/Debug --clean-first` / `cmake --build build/Release --clean-first`；资源以当轮 `arm-none-eabi-size` 与链接器输出为准。
- 当前基线：Debug Flash 113,940 B / RAM 12,304 B；Release Flash 90,504 B / RAM 12,312 B；CCMRAM 0 B。
- FatFs：`FF_USE_LFN=1`、`FF_FS_EXFAT=1`、`FF_CODE_PAGE=932`、`FF_USE_MKFS=1`（exFAT/LFN 去留待用户拍板）。

## 永久红线

- 严禁未获本轮明确指令执行 `git push` 或任何远端操作；未获指令不代替用户提交。
- 本轮只做规范与轻量验收文档，不改 SdCard 的 C/H/CMake/ffconf 源码，不重新烧录，不操作 SD 卡格式化。
- 调试器 RAM 观测不等于物理屏显/物理按键验证；验证结果必须区分口径并标证据。加载配套规范：`工具箱/AGENTS/工程侧/嵌入式-MCU调试规范.md`。

## 未闭环与待决策

- 待人工核实：实体 ST7789 屏显清晰无重叠且 `RESULT: PASS`；物理 KEY1/PA15 短按复测与长按格式化链路；长按格式化后自动测试一次通过。
- 待决策：保留 exFAT/LFN（Release Flash 90,504 B）还是回退纯 FAT32（预计约省 66 KB Flash）。
- 下一阶段：`KEY1` 切换功能；按需切换 F407 硬件 4-bit SDIO + DMA。
