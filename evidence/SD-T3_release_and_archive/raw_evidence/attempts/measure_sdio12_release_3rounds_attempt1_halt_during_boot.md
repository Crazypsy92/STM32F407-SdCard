# SD-T3 Release SDIO 12 MHz 3 轮 64KB 测速原始输出

- 固件：build/Release/SdCard.elf（CLKDIV=2, 12 MHz）
- 会话脚本：写 `g_sd_bench_request=2` 后 `continue`，在 `App_SD_Test_Task` 入口断点读取报告；禁止 `gdb call`。
- 符号地址：App_SD_Test_Task=0x08003df4, g_sd_bench_request=0x20001988, g_sd_bench_report=0x2000198c

```text
0x08001a9e in GetTick_ms ()
Breakpoint 1 at 0x8003df4
Note: automatically using hardware breakpoints for read-only addresses.

Program received signal SIGINT, Interrupt.
0x08001a9e in GetTick_ms ()
=== SD-T3 INITIAL REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee29	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019cc <g_sd_bench_report+64>:	0x00000001	0x00000000	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019ec <g_sd_bench_report+96>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019fc <g_sd_bench_report+112>:	0x00000000	0x00000000	0x00000000	0x00000000
0x20001a0c <g_sd_bench_report+128>:	0x00000000	0x00000000	0x00000000	0x00000000

Breakpoint 1, 0x08003df4 in App_SD_Test_Task ()
=== SD-T3 ROUND 1 REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000000	0x00000000
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee29	0x0000000b	0x00000000	0x00000001
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019cc <g_sd_bench_report+64>:	0x00000001	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019ec <g_sd_bench_report+96>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019fc <g_sd_bench_report+112>:	0x00000000	0x00000000	0x00000000	0x00000000
0x20001a0c <g_sd_bench_report+128>:	0x00000000	0x00000000	0x00000000	0x00000000
halted: PC: 0x08003df6

Breakpoint 1, 0x08003df4 in App_SD_Test_Task ()
=== SD-T3 ROUND 2 REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000004	0x00b71b00
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee29	0x0000000b	0x00000000	0x00000001
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019cc <g_sd_bench_report+64>:	0x00000002	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000000	0x00000000	0x00000001
0x200019ec <g_sd_bench_report+96>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019fc <g_sd_bench_report+112>:	0x00010000	0x00000000	0x00000000	0x00000000
0x20001a0c <g_sd_bench_report+128>:	0x00000000	0x00000000	0x00000000	0x00000001
halted: PC: 0x08003df6

Breakpoint 1, 0x08003df4 in App_SD_Test_Task ()
=== SD-T3 ROUND 3 REPORT ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000004	0x00b71b00
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee29	0x0000000b	0x00000000	0x00000001
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019cc <g_sd_bench_report+64>:	0x00000002	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000000	0x00000000	0x00000001
0x200019ec <g_sd_bench_report+96>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019fc <g_sd_bench_report+112>:	0x00010000	0x00000000	0x00000000	0x00000000
0x20001a0c <g_sd_bench_report+128>:	0x00000000	0x00000000	0x00000000	0x00000002
[Inferior 1 (Remote target) detached]
```

OpenOCD 服务输出（尾部）：
```text
Info : The target is not running when halt was requested, stopping GDB.
Info : The target is not running when halt was requested, stopping GDB.
Info : The target is not running when halt was requested, stopping GDB.
Info : The target is not running when halt was requested, stopping GDB.
Info : halted: PC: 0x08003df6
Info : halted: PC: 0x08003df6
Info : dropped 'gdb' connection
shutdown command invoked
```
