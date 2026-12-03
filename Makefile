# SDK-1.1M / STM32F427VIT6. Standalone build; CubeIDE uses .cproject.
.DEFAULT_GOAL := all

BUILD_DIR ?= build/lab4
PROJECT := csd-lab4
ELF := $(BUILD_DIR)/$(PROJECT).elf
PREFIX ?= arm-none-eabi-
CC := $(PREFIX)gcc
SIZE := $(PREFIX)size
OBJCOPY := $(PREFIX)objcopy
OPT ?= -Og
JOBS ?= $(shell nproc)

FREERTOS := Middlewares/Third_Party/FreeRTOS/Source
HAL_DIR := Drivers/STM32F4xx_HAL_Driver
HAL_MODULES := hal hal_cortex hal_dma hal_dma_ex hal_exti hal_flash \
               hal_flash_ex hal_flash_ramfunc hal_gpio hal_i2c hal_i2c_ex \
               hal_pwr hal_pwr_ex hal_rcc hal_rcc_ex hal_tim hal_tim_ex hal_uart
C_SOURCES := $(wildcard Core/Src/*.c) \
             $(addprefix $(HAL_DIR)/Src/stm32f4xx_,$(addsuffix .c,$(HAL_MODULES))) \
             $(FREERTOS)/tasks.c $(FREERTOS)/queue.c $(FREERTOS)/list.c \
             $(FREERTOS)/portable/GCC/ARM_CM4F/port.c
ASM_SOURCES := Core/Startup/startup_stm32f427vitx.s
OBJECTS := $(addprefix $(BUILD_DIR)/,$(C_SOURCES:.c=.o) $(ASM_SOURCES:.s=.o))
INCLUDES := Core/Inc $(HAL_DIR)/Inc $(HAL_DIR)/Inc/Legacy \
            Drivers/CMSIS/Device/ST/STM32F4xx/Include Drivers/CMSIS/Include \
            $(FREERTOS)/include $(FREERTOS)/portable/GCC/ARM_CM4F
CPU_FLAGS := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
CPPFLAGS += -DUSE_HAL_DRIVER -DSTM32F427xx $(addprefix -I,$(INCLUDES))
CFLAGS += $(CPU_FLAGS) -std=gnu11 $(OPT) -g3 -Wall -Wextra \
          -ffunction-sections -fdata-sections -fstack-usage --specs=nano.specs
LDFLAGS += $(CPU_FLAGS) -TSTM32F427VITX_FLASH.ld --specs=nosys.specs \
           --specs=nano.specs -static -Wl,--gc-sections,-Map=$(BUILD_DIR)/$(PROJECT).map

OPENOCD ?= openocd
OPENOCD_CFG ?= SDK1_1_M FTDBG.cfg
TARGET := STM32F427VITx.cpu
JTAG_SPEED ?= 500
OPENOCD_SCRIPT = $(TARGET) configure -event reset-start {adapter speed $(JTAG_SPEED)}; $(TARGET) configure -event reset-init {adapter speed $(JTAG_SPEED)}; program $(ELF) verify reset exit

.PHONY: all build firmware flush flush-only clean rebuild test
all: build
build:
	$(MAKE) -j$(JOBS) firmware

firmware: $(ELF) $(BUILD_DIR)/$(PROJECT).bin

$(ELF): $(OBJECTS) STM32F427VITX_FLASH.ld Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -Wl,--start-group -lc -lm -Wl,--end-group -o $@
	$(SIZE) $@

$(BUILD_DIR)/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile
	@mkdir -p $(@D)
	$(CC) $(CPU_FLAGS) -g3 -c $< -o $@

$(BUILD_DIR)/$(PROJECT).bin: $(ELF)
	$(OBJCOPY) -O binary $< $@

flush: build
	$(MAKE) flush-only

flush-only:
	@test -f "$(ELF)" || { echo "Run make first: $(ELF) is missing." >&2; exit 1; }
	$(OPENOCD) -s . -f '$(OPENOCD_CFG)' -c '$(OPENOCD_SCRIPT)'

clean:
	$(RM) $(OBJECTS) $(OBJECTS:.o=.d) $(OBJECTS:.o=.su) \
	       $(ELF) $(BUILD_DIR)/$(PROJECT).bin $(BUILD_DIR)/$(PROJECT).map

rebuild:
	$(MAKE) clean
	$(MAKE) build

test:
	python3 tests/run_tests.py

-include $(OBJECTS:.o=.d)

