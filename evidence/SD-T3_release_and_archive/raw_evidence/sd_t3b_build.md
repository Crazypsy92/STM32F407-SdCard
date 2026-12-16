# SD-T3B 干净重编记录（Release SDIO 24 MHz / Soft-SPI Release）

## 1. Release SDIO 24 MHz（默认）
```text
Build type: Release
-- Configuring done (0.0s)
-- Generating done (0.0s)
-- Build files have been written to: /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/build/Release
[1/2] Cleaning additional files...
[2/2] Cleaning all built files...
Cleaning... 27 files.
[1/27] Building ASM object CMakeFiles/SdCard.dir/startup_stm32f407xx.s.obj
[2/27] Building C object CMakeFiles/SdCard.dir/Core/Src/sysmem.c.obj
[3/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/lcd_fonts.c.obj
[4/27] Building C object CMakeFiles/SdCard.dir/Core/Src/gpio.c.obj
[5/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/delay.c.obj
[6/27] Building C object CMakeFiles/SdCard.dir/Core/Src/stm32f4xx_it.c.obj
[7/27] Building C object CMakeFiles/SdCard.dir/Core/Src/syscalls.c.obj
[8/27] Building C object CMakeFiles/SdCard.dir/Core/Src/main.c.obj
[9/27] Building C object CMakeFiles/SdCard.dir/FATFS/ffsystem.c.obj
[10/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/bsp_spi.c.obj
[11/27] Building C object CMakeFiles/SdCard.dir/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_spi.c.obj
[12/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/key_port.c.obj
[13/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/multi_button.c.obj
[14/27] Building C object CMakeFiles/SdCard.dir/FATFS/ffunicode.c.obj
[15/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Core/Src/system_stm32f4xx.c.obj
[16/27] Building C object CMakeFiles/SdCard.dir/FATFS/diskio.c.obj
[17/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/st7789_port.c.obj
[18/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_exti.c.obj
[19/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_gpio.c.obj
[20/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_rcc.c.obj
[21/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/spi_stm32_ll.c.obj
[22/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_utils.c.obj
[23/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/app_sd_test.c.obj
[24/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/sd_sdio.c.obj
[25/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/st7789.c.obj
[26/27] Building C object CMakeFiles/SdCard.dir/FATFS/ff.c.obj
[27/27] Linking C executable SdCard.elf
Memory region         Used Size  Region Size  %age Used
             RAM:       15960 B       128 KB     12.18%
          CCMRAM:           0 B        64 KB      0.00%
           FLASH:       27284 B         1 MB      2.60%
   text	   data	    bss	    dec	    hex	filename
  27156	    120	  15832	  43108	   a864	/home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/build/Release/SdCard.elf
```

## 2. Soft-SPI Release（仅编译，不烧录）
```text
Build type: Release
-- Configuring done (0.0s)
-- Generating done (0.0s)
-- Build files have been written to: /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/build/spi_Release
[1/2] Cleaning additional files...
[2/2] Cleaning all built files...
Cleaning... 27 files.
[1/27] Building ASM object CMakeFiles/SdCard.dir/startup_stm32f407xx.s.obj
[2/27] Building C object CMakeFiles/SdCard.dir/Core/Src/sysmem.c.obj
[3/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/delay.c.obj
[4/27] Building C object CMakeFiles/SdCard.dir/Core/Src/syscalls.c.obj
[5/27] Building C object CMakeFiles/SdCard.dir/Core/Src/gpio.c.obj
[6/27] Building C object CMakeFiles/SdCard.dir/Core/Src/stm32f4xx_it.c.obj
[7/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/bsp_spi.c.obj
[8/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/lcd_fonts.c.obj
[9/27] Building C object CMakeFiles/SdCard.dir/FATFS/ffsystem.c.obj
[10/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/multi_button.c.obj
[11/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/key_port.c.obj
[12/27] Building C object CMakeFiles/SdCard.dir/FATFS/ffunicode.c.obj
[13/27] Building C object CMakeFiles/SdCard.dir/Core/Src/main.c.obj
[14/27] Building C object CMakeFiles/SdCard.dir/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_spi.c.obj
[15/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Core/Src/system_stm32f4xx.c.obj
[16/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/st7789_port.c.obj
[17/27] Building C object CMakeFiles/SdCard.dir/FATFS/diskio.c.obj
[18/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_gpio.c.obj
[19/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/spi_stm32_ll.c.obj
[20/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_utils.c.obj
[21/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_exti.c.obj
[22/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_rcc.c.obj
[23/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/app_sd_test.c.obj
[24/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/sd_spi.c.obj
[25/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/st7789.c.obj
[26/27] Building C object CMakeFiles/SdCard.dir/FATFS/ff.c.obj
[27/27] Linking C executable SdCard.elf
Memory region         Used Size  Region Size  %age Used
             RAM:       15416 B       128 KB     11.76%
          CCMRAM:           0 B        64 KB      0.00%
           FLASH:       26808 B         1 MB      2.56%
   text	   data	    bss	    dec	    hex	filename
  26680	    120	  15288	  42088	   a468	/home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/build/spi_Release/SdCard.elf
```
