# SD-T3 修复后 Release SDIO 24 MHz 3 轮 64KB 测速原始输出

- 固件：build/sdio24_Release/SdCard.elf（SD_USE_SDIO=ON, SD_SDIO_CLK_DIV=0）
- 流程：复位后等待 3s 完成开机基础测试，再以 `init; halt` 预停机附着 GDB；每轮写 `g_sd_bench_request=2` 后 `continue`，在 `App_SD_Test_Task` 入口断点读取完整报告；最后 `monitor resume`。
- 符号地址：App_SD_Test_Task=0x08003df4, g_sd_bench_request=0x20001988, g_sd_bench_report=0x2000198c

```text
0x08003450 in KEY_GetEvent ()
Breakpoint 1 at 0x8003df4
Note: automatically using hardware breakpoints for read-only addresses.

Breakpoint 1, 0x08003df4 in App_SD_Test_Task ()
=== SD-T3 BOOT REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee32	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
0x200019cc <g_sd_bench_report+64>:	0x00000001	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019ec <g_sd_bench_report+96>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019fc <g_sd_bench_report+112>:	0x00000000	0x00000000	0x00000000	0x00000000
0x20001a0c <g_sd_bench_report+128>:	0x00000000	0x00000000	0x00000000	0x00000000
halted: PC: 0x08003df6

Breakpoint 1, 0x08003df4 in App_SD_Test_Task ()
=== SD-T3 ROUND 1 REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000004	0x016e3600
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee32	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
0x200019cc <g_sd_bench_report+64>:	0x00000002	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000001	0x00000001	0x00000000
0x200019ec <g_sd_bench_report+96>:	0x00000001	0x00000001	0x00000001	0x00000001
0x200019fc <g_sd_bench_report+112>:	0x00010000	0x0044bf87	0x00161839	0x0000001b
0x20001a0c <g_sd_bench_report+128>:	0x00000009	0x00000952	0x00001d01	0x00000001
halted: PC: 0x08003df6

Breakpoint 1, 0x08003df4 in App_SD_Test_Task ()
=== SD-T3 ROUND 2 REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000004	0x016e3600
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee32	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
0x200019cc <g_sd_bench_report+64>:	0x00000002	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000001	0x00000001	0x00000000
0x200019ec <g_sd_bench_report+96>:	0x00000001	0x00000001	0x00000001	0x00000001
0x200019fc <g_sd_bench_report+112>:	0x00010000	0x0044d78d	0x001610b9	0x0000001b
0x20001a0c <g_sd_bench_report+128>:	0x00000009	0x0000094f	0x00001d0b	0x00000002
halted: PC: 0x08003df6

Breakpoint 1, 0x08003df4 in App_SD_Test_Task ()
=== SD-T3 ROUND 3 REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000004	0x016e3600
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee32	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
0x200019cc <g_sd_bench_report+64>:	0x00000002	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000001	0x00000001	0x00000000
0x200019ec <g_sd_bench_report+96>:	0x00000001	0x00000001	0x00000001	0x00000001
0x200019fc <g_sd_bench_report+112>:	0x00010000	0x0044cd94	0x00160018	0x0000001b
0x20001a0c <g_sd_bench_report+128>:	0x00000009	0x00000950	0x00001d21	0x00000003
[Inferior 1 (Remote target) detached]
```

OpenOCD 输出（尾部）：
```text
Info : device id = 0x101f6413
Info : flash size = 1024 KiB
Info : flash size = 512 bytes
Info : halted: PC: 0x08003df6
Info : halted: PC: 0x08003df6
Info : halted: PC: 0x08003df6
Info : dropped 'gdb' connection
shutdown command invoked
```
