# DSO-510 custom firmware
# Requires arm-none-eabi-gcc (provided by the repository's nix dev shell).

CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
SIZE    := $(CROSS)size

BUILD   := build
PORT    ?= /dev/ttyACM0
TARGET  := $(BUILD)/dso510-custom

SRCS    := src/reset.S src/startup.c src/dso510.c src/dso510_scope.c src/dso510_gui.c src/font5x7.c src/usb_serial.c src/dso510_update.c src/main.c
USB_SRCS := third_party/at32usb/at32f403a_407_usb.c \
            third_party/at32usb/usbd_core.c \
            third_party/at32usb/usbd_int.c \
            third_party/at32usb/usbd_sdr.c \
            third_party/at32usb/cdc_class.c \
            third_party/at32usb/cdc_desc.c
OBJS    := $(patsubst src/%.c,$(BUILD)/%.o,$(patsubst src/%.S,$(BUILD)/%.o,$(SRCS))) \
           $(patsubst third_party/%.c,$(BUILD)/third_party/%.o,$(USB_SRCS))

CFLAGS  := -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 \
           -O2 -g -Wall -Wextra -std=gnu11 \
           -ffunction-sections -fdata-sections -fno-common \
           -I third_party/at32usb -I include -I src -DAT32F403AVGT7
LDFLAGS := -T dso510.ld -Wl,--gc-sections -Wl,-Map=$(TARGET).map \
           -specs=nano.specs -specs=nosys.specs

.PHONY: all clean size disasm update

all: $(TARGET).bin $(TARGET).hex size

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: src/%.S | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/third_party/%.o: third_party/%.c | $(BUILD)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJS) dso510.ld | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

# The image is written as-is (0x6644 bytes, no padding to the stock 0x45480
# app size).  Neither the vendor IAP nor the in-app updater checks the image
# size, so the unused tail of the app region is left alone.
$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

size: $(TARGET).elf
	$(SIZE) $<

disasm: $(TARGET).elf
	$(OBJDUMP) -d -S $< | less

update: $(TARGET).bin
	python3 tools/update.py --port $(PORT) $(TARGET).bin

clean:
	rm -rf $(BUILD)
