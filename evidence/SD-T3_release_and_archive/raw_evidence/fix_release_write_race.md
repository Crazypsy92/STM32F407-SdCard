# SD-T3 Release -Os 写时序问题定位与修复证据

- 现象：修复前 Release SDIO 12 MHz 固件复位后开机基础测试 `write_res=1 (FR_DISK_ERR)`、`result_pass=0`；同一源码 Debug (-O0) 固件通过。
- 复现：`openocd ... -c "init; reset run; shutdown"` 后等待 3 s，GDB 预停机读取 `g_sd_bench_report`；连续 3 次复位均失败。原始 GDB 输出见下方。
- 临时诊断（已回退，不进入终版）：在 `sdio_transfer()` 内记录 `g_sdio_dbg[16]`；失败样本中：

  - `is_write=1, multi=0, bytes=0x200, cmd_arg=0x20, cmd_st=0, RESP1=0x900`
  - 写 `DCTRL=0x99` 后立即回读为 `0x98`（DTEN 位丢失），`STA=0x105000`
  - 循环结束 `st=1 (SD_ERR_TIMEOUT)`、`elapsed=1000 ms`、`DMA TC done=0`、`STA=0`、`DCOUNT=0x200`

- 根因定位：写路径在 `LL_DMA_EnableStream()` 后立刻连续两次写 `SDIO->DCTRL`（先 `DMAEN` 再 `DMAEN|DTEN`）；`-Os` 压缩了这段写间隔，AHB(DMA) 与 APB(SDIO) 的写序/生效延迟使 `DTEN` 未生效，数据通路超时。Debug 的 -O0 调用/指令间隔较大，掩盖了该时序问题。

- 最小修复（`BSP/Src/sd_sdio.c`）：写路径把 `LL_DMA_EnableStream()` 提前到 CMD24/25 命令阶段，保持 DPSM(DTEN) 关闭，待 R1 成功后再**单次**写入 `DCTRL = dctrl | DTEN`（与读路径提前使能 DMA 的思路一致）。

- 修复后验证：Release 12 MHz 连续 3 次复位开机基础测试 PASS；Release 12/24 MHz 各 3 轮 64 KB 测速校验全部 PASS（见 `measure_sdio12_release_fixed_3rounds.md`、`measure_sdio24_release_fixed_3rounds.md`）。

## 修复前 Release 3 次复位的报告片段（失败）

```text
--- reset 1 ---
0x08003480 in KEY_Task ()
=== REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee29	0x0000000b	0x00000000	0x00000001
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000000	0x00000000	0x00000000
[Inferior 1 (Remote target) detached]
```

```text
--- reset 2 ---
0x08003e0c in App_SD_Test_Task ()
=== REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee29	0x0000000b	0x00000000	0x00000001
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000000	0x00000000	0x00000000
[Inferior 1 (Remote target) detached]
```

```text
--- reset 3 ---
0x08003486 in KEY_Task ()
=== REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee29	0x0000000b	0x00000000	0x00000001
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000000	0x00000000	0x00000000
[Inferior 1 (Remote target) detached]
```

## 修复前临时诊断快照（Release diag 构建，失败）

```text
0x08003456 in KEY_GetEvent ()
=== PC ===
$1 = 0x8003456
=== g_sdio_dbg[16] ===
0x20001a24 <g_sdio_dbg>:	0x00000001	0x00000001	0x00000000	0x00000200
0x20001a34 <g_sdio_dbg+16>:	0x00000020	0x00000000	0x00000900	0x00000098
0x20001a44 <g_sdio_dbg+32>:	0x00105000	0x00000000	0x00000000	0x00000001
0x20001a54 <g_sdio_dbg+48>:	0x00000098	0x00000200	0x000003e8	0x00000000
=== report ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee2c	0x0000000b	0x00000000	0x00000001
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019cc <g_sd_bench_report+64>:	0x00000001	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019ec <g_sd_bench_report+96>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019fc <g_sd_bench_report+112>:	0x00000000	0x00000000	0x00000000	0x00000000
0x20001a0c <g_sd_bench_report+128>:	0x00000000	0x00000000	0x00000000	0x00000000
=== SDIO regs ===
0x40012c00:	0x00000003	0x00000902	0x00000020	0x00000458
0x40012c10:	0x00000018	0x00000900	0x5b590000	0x752f7f80
0x40012c20:	0x0a404086	0x00ffffff	0x00000200	0x00000098
0x40012c30:	0x00000200	0x00000000
=== DMA2 S6 ===
0x400264a0:	0x08a35460	0x0000fffb	0x40012c80	0x20001a70
0x400264b0:	0x00000000	0x00000027
[Inferior 1 (Remote target) detached]
```

## 修复后 Release 3 次复位报告（PASS）

```text
--- reset 1 ---
0x08003432 in KEY_GetEvent ()
=== REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee2c	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
[Inferior 1 (Remote target) detached]
```

```text
--- reset 2 ---
0x08001956 in main ()
=== REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee2c	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
[Inferior 1 (Remote target) detached]
```

```text
--- reset 3 ---
0x08003482 in KEY_Task ()
=== REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee2c	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
[Inferior 1 (Remote target) detached]
```

## 修复后二进制哈希（与最终交付构建一致）

- Release 12 MHz：`30f0d780dfbb5e0ba89bdf4d2939ca0b4405b75c8109352fc9d9910908aef7ea` (`build/sdio12_Release/SdCard.bin`)
- Release 24 MHz / 默认：`c5fa26311eaa6374b75fb69280c2b99f980f7f1656cf514444a0befdf1524649` (`build/Release/SdCard.bin`, `build/sdio24_Release/SdCard.bin`)
