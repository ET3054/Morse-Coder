# Morsecode-Encoder/-Decoder, Firmware 2.2
# make -> build/Morse_Firmware_2-2_Menue.hex (arm-none-eabi-gcc)
TARGET  = Morse_Firmware_2-2_Menue
PREFIX  = arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

HAL = Drivers/STM32F1xx_HAL_Driver/Src
C_SOURCES = \
  Core/Src/main.c Core/Src/app.c Core/Src/lcd_i2c.c Core/Src/morse.c \
  Core/Src/stm32f1xx_it.c Core/Src/stm32f1xx_hal_msp.c Core/Src/system_stm32f1xx.c \
  $(HAL)/stm32f1xx_hal.c $(HAL)/stm32f1xx_hal_adc.c $(HAL)/stm32f1xx_hal_adc_ex.c \
  $(HAL)/stm32f1xx_hal_cortex.c $(HAL)/stm32f1xx_hal_dma.c $(HAL)/stm32f1xx_hal_exti.c \
  $(HAL)/stm32f1xx_hal_flash.c $(HAL)/stm32f1xx_hal_flash_ex.c $(HAL)/stm32f1xx_hal_gpio.c \
  $(HAL)/stm32f1xx_hal_gpio_ex.c $(HAL)/stm32f1xx_hal_i2c.c $(HAL)/stm32f1xx_hal_pwr.c \
  $(HAL)/stm32f1xx_hal_rcc.c $(HAL)/stm32f1xx_hal_rcc_ex.c $(HAL)/stm32f1xx_hal_uart.c
ASM_SOURCES = Core/Startup/startup_stm32f103xb.s

MCU  = -mcpu=cortex-m3 -mthumb
DEFS = -DUSE_HAL_DRIVER -DSTM32F103xB
INCS = -ICore/Inc -IDrivers/STM32F1xx_HAL_Driver/Inc \
       -IDrivers/CMSIS/Device/ST/STM32F1xx/Include -IDrivers/CMSIS/Include
CFLAGS  = $(MCU) $(DEFS) $(INCS) -Os -g -Wall -ffunction-sections -fdata-sections -std=gnu11
LDFLAGS = $(MCU) -TCore/STM32F103C8_FLASH.ld --specs=nano.specs --specs=nosys.specs \
          -Wl,--gc-sections -Wl,-Map=build/$(TARGET).map -Wl,--print-memory-usage

OBJS = $(addprefix build/,$(notdir $(C_SOURCES:.c=.o))) $(addprefix build/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

all: build/$(TARGET).elf build/$(TARGET).hex build/$(TARGET).bin

build/%.o: %.c | build
	$(CC) -c $(CFLAGS) $< -o $@
build/%.o: %.s | build
	$(CC) -c $(MCU) $< -o $@
build/$(TARGET).elf: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@
build/%.hex: build/%.elf
	$(OBJCOPY) -O ihex $< $@
build/%.bin: build/%.elf
	$(OBJCOPY) -O binary -S $< $@
build:
	mkdir -p build
clean:
	rm -rf build
.PHONY: all clean
