##############################################################################
# Makefile for Krokomierz STM32 Pedometer Application
#
# Target: STM32L4S5VIT6 (B-L4S5I-IOT01A board)
# Toolchain: arm-none-eabi-gcc
#
# Usage:
#   make          - Build the project (default: release)
#   make debug    - Build with debug symbols
#   make clean    - Remove build artifacts
#   make flash    - Flash the binary to the board (via st-flash)
#   make openocd  - Flash via OpenOCD
#   make size     - Print firmware size information
##############################################################################

# Project name
TARGET = krokomierz_stm32

# Build output directory
BUILD_DIR = build

# Toolchain
PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
CP = $(PREFIX)objcopy
SZ = $(PREFIX)size
HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S

##############################################################################
# Source files
##############################################################################

# C sources
C_SOURCES = \
    Src/main.c \
    Src/pedometer.c \
    Src/wifi_manager.c \
    Src/mqtt_client.c \
    Src/stm32l4xx_it.c \
    Src/system_stm32l4xx.c \
    Lib/paho-mqtt/MQTTPacket/MQTTPacket.c \
    Lib/paho-mqtt/MQTTPacket/MQTTConnectClient.c \
    Lib/paho-mqtt/MQTTPacket/MQTTPublishClient.c \
    Lib/paho-mqtt/MQTTPacket/MQTTFormat.c

# ASM sources (startup file - provided by STM32Cube)
ASM_SOURCES = \
    Drivers/CMSIS/Device/ST/STM32L4xx/Source/Templates/gcc/startup_stm32l4s5xx.s

##############################################################################
# Include paths
##############################################################################

C_INCLUDES = \
    -IInc \
    -ILib/paho-mqtt/MQTTPacket \
    -IDrivers/CMSIS/Include \
    -IDrivers/CMSIS/Device/ST/STM32L4xx/Include \
    -IDrivers/STM32L4xx_HAL_Driver/Inc \
    -IDrivers/BSP/B-L4S5I-IOT01 \
    -IDrivers/BSP/Components/lsm6dsl \
    -IDrivers/BSP/Components/ism43362

##############################################################################
# MCU flags for Cortex-M4 with FPU
##############################################################################

CPU = -mcpu=cortex-m4
FPU = -mfpu=fpv4-sp-d16
FLOAT-ABI = -mfloat-abi=hard
MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

##############################################################################
# Compiler flags
##############################################################################

# MCU defines
C_DEFS = \
    -DSTM32L4S5xx \
    -DUSE_HAL_DRIVER

# Optimization
OPT = -Os

# Compiler flags
CFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT)
CFLAGS += -Wall -Wextra -Werror
CFLAGS += -fdata-sections -ffunction-sections
CFLAGS += -std=c99

# Debug flags
ifeq ($(DEBUG), 1)
CFLAGS += -g3 -gdwarf-2 -O0
OPT = -O0
else
CFLAGS += -DNDEBUG
endif

# Generate dependency files
CFLAGS += -MMD -MP -MF"$(@:%.o=%.d)"

# Assembler flags
ASFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections

##############################################################################
# Linker flags
##############################################################################

# Linker script
LDSCRIPT = STM32L4S5VITx_FLASH.ld

# Libraries
LIBS = -lc -lm -lnosys
LIBDIR =

# Linker flags
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBDIR) $(LIBS)
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -Wl,--print-memory-usage

##############################################################################
# Build rules
##############################################################################

# Default target
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

# Debug build
debug: DEBUG = 1
debug: all

# Object files
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))

OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

# Compile C sources
$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

# Compile ASM sources
$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(ASFLAGS) $< -o $@

# Link
$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@

# Generate hex file
$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(HEX) $< $@

# Generate binary file
$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(BIN) $< $@

# Create build directory
$(BUILD_DIR):
	mkdir -p $@

##############################################################################
# Utility targets
##############################################################################

# Print firmware size
size: $(BUILD_DIR)/$(TARGET).elf
	$(SZ) --format=berkeley $<

# Flash via st-flash (STLink)
flash: $(BUILD_DIR)/$(TARGET).bin
	st-flash write $< 0x08000000

# Flash via OpenOCD
openocd: $(BUILD_DIR)/$(TARGET).elf
	openocd -f interface/stlink.cfg -f target/stm32l4x.cfg \
		-c "program $< verify reset exit"

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR)

##############################################################################
# Dependencies
##############################################################################

-include $(wildcard $(BUILD_DIR)/*.d)

##############################################################################
# Phony targets
##############################################################################

.PHONY: all debug clean flash openocd size
