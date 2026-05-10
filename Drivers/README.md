# Drivers Directory

This directory must contain the STM32 HAL/BSP drivers from the STM32CubeL4 firmware package.
These drivers are not included in this repository due to their size but are required for building.

## Expected Directory Structure

After setup, this directory should contain:

```
Drivers/
├── CMSIS/
│   ├── Include/                          (ARM CMSIS core headers: core_cm4.h, etc.)
│   └── Device/ST/STM32L4xx/
│       ├── Include/                      (stm32l4xx.h, stm32l4s5xx.h, system_stm32l4xx.h)
│       └── Source/Templates/gcc/
│           └── startup_stm32l4s5xx.s     (GCC startup file referenced by Makefile)
├── STM32L4xx_HAL_Driver/
│   ├── Inc/                              (HAL header files: stm32l4xx_hal.h, etc.)
│   └── Src/                              (HAL source files: stm32l4xx_hal.c, etc.)
└── BSP/
    ├── B-L4S5I-IOT01/                    (Board-specific BSP for the IoT node)
    └── Components/
        ├── lsm6dsl/                      (LSM6DSL accelerometer/gyroscope driver)
        └── ism43362/                     (ISM43362 Wi-Fi module driver)
```

## How to Fetch the Drivers

### Option 1: Git Clone (Recommended)

Clone the STM32CubeL4 repository and copy the required directories:

```bash
# Clone the STM32CubeL4 repository (large, ~1.5 GB)
git clone https://github.com/STMicroelectronics/STM32CubeL4.git /tmp/STM32CubeL4

# Copy the required driver directories into this project
cp -r /tmp/STM32CubeL4/Drivers/CMSIS Drivers/CMSIS
cp -r /tmp/STM32CubeL4/Drivers/STM32L4xx_HAL_Driver Drivers/STM32L4xx_HAL_Driver
cp -r /tmp/STM32CubeL4/Drivers/BSP Drivers/BSP
```

Alternatively, clone only the required subset using sparse checkout:

```bash
git clone --filter=blob:none --sparse https://github.com/STMicroelectronics/STM32CubeL4.git /tmp/STM32CubeL4
cd /tmp/STM32CubeL4
git sparse-checkout set Drivers/CMSIS Drivers/STM32L4xx_HAL_Driver Drivers/BSP
```

### Option 2: STM32CubeMX

1. Open STM32CubeMX and create a project for the B-L4S5I-IOT01A board.
2. Generate the project - CubeMX will download and place the HAL/BSP files automatically.
3. Copy the generated `Drivers/` content into this directory.

### Option 3: Direct Download

Download the STM32CubeL4 package from ST:
https://www.st.com/en/embedded-software/stm32cubel4.html

Extract and copy the `Drivers/` directory contents here.

## Verification

After setup, verify these key files exist:

```bash
ls Drivers/CMSIS/Device/ST/STM32L4xx/Source/Templates/gcc/startup_stm32l4s5xx.s
ls Drivers/STM32L4xx_HAL_Driver/Inc/stm32l4xx_hal.h
ls Drivers/BSP/B-L4S5I-IOT01/stm32l4s5i_iot01.h
ls Drivers/BSP/Components/lsm6dsl/lsm6dsl.h
ls Drivers/BSP/Components/ism43362/ism43362.h
```

If all files are present, the project should build with `make` (requires `arm-none-eabi-gcc`).
