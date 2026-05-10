# Drivers Directory

This directory should contain the STM32 HAL/BSP drivers from STM32CubeL4:

```
Drivers/
├── CMSIS/
│   ├── Include/              (ARM CMSIS core headers)
│   └── Device/ST/STM32L4xx/  (Device-specific headers and startup)
├── STM32L4xx_HAL_Driver/
│   ├── Inc/                  (HAL header files)
│   └── Src/                  (HAL source files)
└── BSP/
    ├── B-L4S5I-IOT01/        (Board-specific BSP)
    └── Components/
        ├── lsm6dsl/          (Accelerometer driver)
        └── ism43362/         (Wi-Fi module driver)
```

## Setup Instructions

1. Download STM32CubeL4 from: https://github.com/STMicroelectronics/STM32CubeL4
2. Copy the relevant driver directories into this folder.
3. Alternatively, use STM32CubeMX to generate the project with required drivers.
