# SD-T3 Release 构建日志 — spi_release

- 配置：SD_USE_SDIO=OFF, SD_SDIO_CLK_DIV=2, CMAKE_BUILD_TYPE=Release (-Os -g0)
- 编译：arm-none-eabi-gcc 14.2.1
- 命令：`cmake -S . -B build/spi_Release -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Release -DSD_USE_SDIO=OFF -DSD_SDIO_CLK_DIV=2` 然后 `cmake --build build/spi_Release --clean-first`

```text
[1/2] Cleaning additional files...
[2/2] Cleaning all built files...
Cleaning... 27 files.
[1/27] Building ASM object CMakeFiles/SdCard.dir/startup_stm32f407xx.s.obj
[2/27] Building C object CMakeFiles/SdCard.dir/Core/Src/sysmem.c.obj
[3/27] Building C object CMakeFiles/SdCard.dir/Core/Src/syscalls.c.obj
[4/27] Building C object CMakeFiles/SdCard.dir/Core/Src/stm32f4xx_it.c.obj
[5/27] Building C object CMakeFiles/SdCard.dir/Core/Src/gpio.c.obj
[6/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/lcd_fonts.c.obj
[7/27] Building C object CMakeFiles/SdCard.dir/Core/Src/main.c.obj
[8/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/bsp_spi.c.obj
[9/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/delay.c.obj
[10/27] Building C object CMakeFiles/SdCard.dir/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_spi.c.obj
[11/27] Building C object CMakeFiles/SdCard.dir/FATFS/ffsystem.c.obj
[12/27] Building C object CMakeFiles/SdCard.dir/FATFS/ffunicode.c.obj
[13/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/multi_button.c.obj
[14/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/key_port.c.obj
[15/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_gpio.c.obj
[16/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Core/Src/system_stm32f4xx.c.obj
[17/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/spi_stm32_ll.c.obj
[18/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_exti.c.obj
[19/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_rcc.c.obj
[20/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/st7789_port.c.obj
[21/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_utils.c.obj
[22/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/app_sd_test.c.obj
[23/27] Building C object CMakeFiles/SdCard.dir/FATFS/diskio.c.obj
[24/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/sd_spi.c.obj
[25/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/st7789.c.obj
[26/27] Building C object CMakeFiles/SdCard.dir/FATFS/ff.c.obj
[27/27] Linking C executable SdCard.elf
Memory region         Used Size  Region Size  %age Used
             RAM:       15408 B       128 KB     11.76%
          CCMRAM:           0 B        64 KB      0.00%
           FLASH:       26716 B         1 MB      2.55%
   text	   data	    bss	    dec	    hex	filename
  26588	    120	  15280	  41988	   a404	/home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/build/spi_Release/SdCard.elf
```
