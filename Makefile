# PillOS for SAMD21 (Arduino Zero / XIAO SAMD21) - Makefile
#   make        build build/PillOS.elf/.bin/.hex
#   make flash  flash via pyOCD (CMSIS-DAP probe)
# No make? Use `python tools/build.py` (same result, finds your compiler).

TARGET    := PillOS
BUILD_DIR := build
FIRMWARE  := firmware

CROSS_COMPILE ?= arm-none-eabi-
CC      := $(CROSS_COMPILE)gcc
OBJCOPY := $(CROSS_COMPILE)objcopy
SIZE    := $(CROSS_COMPILE)size

ARCH := -mcpu=cortex-m0plus -mthumb -mabi=aapcs

CFLAGS := $(ARCH) -std=c11 -O2 -g3 -Wall -Wextra \
          -ffunction-sections -fdata-sections -I$(FIRMWARE)

LDFLAGS := $(ARCH) -T$(FIRMWARE)/samd21.ld -specs=nano.specs \
           -Wl,--gc-sections -Wl,--no-warn-rwx-segments \
           -Wl,-Map=$(BUILD_DIR)/$(TARGET).map \
           -Wl,--print-memory-usage -lc -lm

SRCS := $(wildcard $(FIRMWARE)/*.c)
OBJS := $(patsubst $(FIRMWARE)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

ELF := $(BUILD_DIR)/$(TARGET).elf
BIN := $(BUILD_DIR)/$(TARGET).bin
HEX := $(BUILD_DIR)/$(TARGET).hex

all: $(ELF) $(BIN) $(HEX)
	@$(SIZE) $(ELF)

$(BUILD_DIR)/%.o: $(FIRMWARE)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS) $(FIRMWARE)/samd21.ld
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(HEX): $(ELF)
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

flash: $(HEX)
	pyocd flash --target atsamd21g18a $(HEX)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean flash
