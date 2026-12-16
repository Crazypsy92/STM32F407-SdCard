# SD-T3 -Wextra 只读检查（四文件，SDIO 与软 SPI 两个编译分支）

- 工具：arm-none-eabi-gcc 14.2.1；在原有编译参数上仅追加 `-Wextra -fsyntax-only`，不改构建配置、不生成目标文件。

| 文件 | 编译分支 | 返回码 | 诊断 |
|---|---|---:|---|
| `BSP/Src/app_sd_test.c` | SDIO(default 24MHz) | 0 | 无 |
| `FATFS/diskio.c` | SDIO(default 24MHz) | 0 | 无 |
| `BSP/Src/sd_sdio.c` | SDIO(default 24MHz) | 0 | 无 |
| `BSP/Src/app_sd_test.c` | Soft-SPI | 0 | 无 |
| `FATFS/diskio.c` | Soft-SPI | 0 | 无 |
| `BSP/Src/sd_spi.c` | Soft-SPI | 0 | 无 |

```text
== BSP/Src/app_sd_test.c [SDIO(default 24MHz)] rc=0
(no diagnostics)
== FATFS/diskio.c [SDIO(default 24MHz)] rc=0
(no diagnostics)
== BSP/Src/sd_sdio.c [SDIO(default 24MHz)] rc=0
(no diagnostics)
== BSP/Src/app_sd_test.c [Soft-SPI] rc=0
(no diagnostics)
== FATFS/diskio.c [Soft-SPI] rc=0
(no diagnostics)
== BSP/Src/sd_spi.c [Soft-SPI] rc=0
(no diagnostics)
```
