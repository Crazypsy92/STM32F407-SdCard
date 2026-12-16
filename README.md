# STM32F407ZGT6 SdCard

STM32F407ZGT6 核心板上的 SD/TF 卡读写与 ST7789 显示示例。应用层使用裁剪后的 FatFs，存储后端在编译期二选一：硬件 SDIO 4-bit + DMA2，或原 GPIO 模拟 SPI。板载 KEY1 用于切页、重跑当前页与长按格式化 FAT32。

## 硬件平台与引脚映射

- MCU：STM32F407ZGT6（Cortex-M4F，SYSCLK 168 MHz，PLL48CLK 48 MHz 供 SDIO）
- TF 卡座直连 3V3（无供电开关），同一组引脚按后端复用：
  - **SDIO 4-bit**：`PC8~PC11 = D0~D3`，`PC12 = CLK`，`PD2 = CMD`，AF12，全部内部上拉
  - **Soft-SPI**：`SCK = PC12`，`MOSI = PD2`，`MISO = PC8`，`CS = PC11`；`PC9/PC10`（D1/D2）上拉输入
- **ST7789**：SPI3 `SCK = PB3`、`MOSI = PB5`（AF6，21 MHz），`CS = PD11`、`DC = PD12`、`BL = PD13`，无复位脚（软件复位）
- **KEY1**：`PA15` 上拉输入（低有效，需 `SWJ_NOJTAG` 重映射）；**LED**：`PC13`（低电平点亮）

## 编译期后端与时钟参数

| CMake 变量 | 默认 | 说明 |
|---|---|---|
| `SD_USE_SDIO` | `ON` | `ON` 编译 `sd_sdio.c`（SDIO 4-bit + DMA2）；`OFF` 编译 `sd_spi.c`（GPIO 模拟 SPI，约 250 kHz 初始化） |
| `SD_SDIO_CLK_DIV` | `0` | `CLKCR.CLKDIV`；`SDIO_CK = 48 MHz / (CLKDIV + 2)`，`0 = 24 MHz`（默认），`2 = 12 MHz`（回退） |

工具链：`arm-none-eabi-gcc 14.2.1`，CMake + Ninja；Debug 为 `-O0 -g3`，Release 为 `-Os -g0`；全局 `-Wall -fstack-usage`。

```bash
# 默认 Release：SDIO 4-bit，24 MHz
cmake -S . -B build/Release -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/Release --clean-first

# SDIO 12 MHz 回退
cmake -S . -B build/sdio12_Release -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Release \
  -DSD_USE_SDIO=ON -DSD_SDIO_CLK_DIV=2
cmake --build build/sdio12_Release --clean-first

# Soft-SPI 后端（本轮只做 Release 编译核对，未烧录）
cmake -S . -B build/spi_Release -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Release \
  -DSD_USE_SDIO=OFF
cmake --build build/spi_Release --clean-first

# OpenOCD 烧录（ST-Link/SWD）
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
  -c "program build/Release/SdCard.elf verify reset exit"
```

## KEY1 交互与双页面

- **页面 1（基础校验）**：显示后端标题与 `Init(ms) / Type / Size / Mount / Write / Read / RESULT`，覆盖 `0:/SDTEST.TXT` 写入与读回校验。
- **页面 2（64 KB 测速）**：文件 `0:/SDBENCH.BIN`，4 KB × 16 顺序写/读，读回逐字校验；显示 Init、Write/Read KB/s、Verify、RESULT。首次进入该页自动执行一次测速。
- **KEY1**：
  - 短按：页面 1 ↔ 页面 2 切换
  - 双击：重跑当前页面（页面 1 基础测试 / 页面 2 测速）；双击判定窗口由 `multi_button` 的 `SHORT_TICKS = 400 / 5 = 80 ticks`（**400 ms**，实测由 300 ms 放宽）决定，两次单击间隔超过 400 ms 会判为两次单击
  - 长按约 1 s：格式化 FAT32（`FM_FAT32 | FM_SFD`）并自动续跑基础测试；无自动格式化路径
- 调试观测：`g_sd_bench_report`（magic `0x53444232`，152 B）记录初始化/文件系统/测速/校验/按键计数；其中 `bus_width`（4/1）与 `clock_hz`（24,000,000/12,000,000）在基础测试与测速完成后写入真实值，`key_single_count`/`key_double_count`（400 ms 窗口）可一次读取区分单击切页与双击重跑。`g_sd_bench_request`（4 B，`1=基础`、`2=测速`、`3=格式化+基础`）供调试器写 RAM 标志 + `resume` 触发，禁止在 halt 状态下用 `gdb call` 调用阻塞函数。

## 最终实测对比

测速口径：64 KB 文件、4 KB 分块 × 16、DWT `CYCCNT` 计时、读回逐字校验；SDIO 12 MHz 与 24 MHz 均为 Release `-Os` 修复后固件连续 3 轮结果。

| 后端 / 时钟 | 构建 | Flash (B) | RAM (B) | 初始化 | 顺序写 KB/s | 顺序读 KB/s | DMA |
|---|---|---:|---:|---:|---:|---:|:---:|
| Soft-SPI（约 250 kHz 初始化） | Release（V1.0 仅编译）/ Debug 速率引用 SD-T2 | 26,808（V1.0）/ 44,988（SD-T2 Debug） | 15,416（V1.0）/ 15,408（SD-T2 Debug） | 12 ms（SD-T2 Debug 实测） | 49（SD-T2 Debug） | 55（SD-T2 Debug） | 否 |
| SDIO 4-bit，12 MHz（`CLKDIV=2`） | Release（SD-T3 基线，V1.0 未重编） | 27,260 | 15,960 | 11 ms | 2,241（2239–2243，3 轮） | 4,496（4490–4504，3 轮） | 是 |
| SDIO 4-bit，24 MHz（`CLKDIV=0`，默认） | Release（V1.0） | 27,284 | 15,960 | 11 ms | 2,388（V1.0 单轮） | 7,455（V1.0 单轮） | 是 |

- SDIO DMA：读 DMA2 Stream3 Channel4、写 DMA2 Stream6 Channel4；`PFCTRL`、FIFO FULL、INCR4，16 字节对齐缓冲（不对齐走 512 B bounce）。
- SD-T3 基线下 SDIO 12/24 MHz 的 6 轮 64 KB 测速及开机基础测试全部 PASS；V1.0 最终源码 Release 24 MHz 单次批处理验证 1 轮 PASS（`bench_verify_ok=1`、`bench_result_pass=1`，校验零错误），开机基础测试 `bus_width=4`、`clock_hz=24,000,000`、`result_pass=1`。
- Soft-SPI Release 仅编译核对体积与 0 warning，未烧录；表中 Soft-SPI 速率为 SD-T2 阶段 Debug 基线实测值。SDIO Debug（24 MHz 默认）47,480 B / 15,952 B、Soft-SPI Debug 44,988 B / 15,408 B 为 SD-T3 历史基线（V1.0 未重编 Debug）。
- 关键栈占用（Release `-Os`）：`App_SD_Test_Run` 56 B、`App_SD_Test_RunBench` 56 B、`App_SD_Test_FormatAndRun` 48 B、`sdio_transfer` 48 B、`SD_Init` 48 B；全工程最大单帧 `format_card` 536 B，远低于链接脚本 `_Min_Stack_Size = 8192 B`。

## 硬件与调试注意事项

1. **SPI 模式锁卡**：TF 卡座直连 3V3 无供电开关，SPI 与 SDIO 不能热切换。烧录 Soft-SPI 固件并运行后，卡会停留在 SPI 模式；必须**断电重启或拔插 TF 卡**，SDIO 固件才能重新正常初始化（无需重烧）。反之 SDIO → Soft-SPI 同样需要断电。
2. **Release 写时序（`-Os` 下连续双写 `SDIO_DCTRL` 导致 `DTEN` 丢失）**：`-Os` 下使能 DMA Stream 后立刻连续写 `DCTRL`（先 `DMAEN` 再 `DTEN`），`DTEN` 可能丢失并导致写超时；当前实现将 DMA 使能提前到 CMD24/25 命令阶段，命令成功后再单次写 `DMAEN|DTEN`。
3. **调试器安全**：禁止在 GDB halt 状态下 `call` 带延时/中断/写卡的阻塞函数；用写 RAM 请求标志 + `resume` 触发。调试结束前必须 `resume`/复位运行。避免在 SDIO 初始化或数据传输中途 halt，可能破坏正在进行的卡事务。
4. **长按格式化**：KEY1 长按约 1 s 是唯一格式化入口，会清空 TF 卡内容，勿误触；格式化后自动执行基础测试。

验收台账见 [`evidence/INDEX.md`](evidence/INDEX.md)，本轮 SD-T3 记录见 [`evidence/SD-T3_release_and_archive/验收卡.md`](evidence/SD-T3_release_and_archive/验收卡.md)。
