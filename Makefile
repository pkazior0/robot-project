TARGET = robot
BUILD_DIR = build

CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE = arm-none-eabi-size
FLASH_TOOL = st-flash

MCU_FLAGS = -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb

INCLUDES = -I STM32_drivers/CMSIS/Include \
		   -I STM32_drivers/CMSIS/Device/ST/STM32L4xx/Include \
		   -I src/common \
		   -I src/drivers \
		   -I src/app

C_DEFS = -DSTM32L476xx

CPPCHECK = cppcheck

FORMAT = clang-format

CFLAGS = $(MCU_FLAGS) $(C_DEFS) -Og -Wall -Wextra -g -ffunction-sections -fdata-sections -MMD -MP $(INCLUDES)
ASFLAGS = $(MCU_FLAGS) -g $(INCLUDES)
LDFLAGS = $(MCU_FLAGS) -T STM32_drivers/STM32L476xx_FLASH.ld -specs=nano.specs -specs=nosys.specs \
          -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/$(TARGET).map

SRCS_C = $(wildcard src/*.c src/*/*.c)
         
SRCS_CDRIVE = STM32_drivers/system_stm32l4xx.c \
		 	  STM32_drivers/syscalls.c

SRCS_S = STM32_drivers/startup_stm32l476xx.s

OBJS = $(patsubst src/%.c,$(BUILD_DIR)/src/%.o,$(SRCS_C)) \
	   $(patsubst STM32_drivers/%.c,$(BUILD_DIR)/STM32_drivers/%.o,$(SRCS_CDRIVE)) \
       $(patsubst STM32_drivers/%.s,$(BUILD_DIR)/STM32_drivers/%.o,$(SRCS_S))

.PHONY: all flash clean cppcheck format format-check full test

all: $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR)/src/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/STM32_drivers/%.o: STM32_drivers/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@	

$(BUILD_DIR)/STM32_drivers/%.o: STM32_drivers/%.s
	mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJS) STM32_drivers/STM32L476xx_FLASH.ld
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash: $(BUILD_DIR)/$(TARGET).bin
	$(FLASH_TOOL) write $< 0x08000000

clean:
	rm -rf $(BUILD_DIR)

cppcheck:
	@$(CPPCHECK) --quiet --enable=all --error-exitcode=1 --inline-suppr \
	--suppress=checkersReport \
	--suppress=unmatchedSuppression \
	--suppress=missingIncludeSystem \
	--suppress=unusedFunction \
	--suppress=staticFunction \
	--suppress=normalCheckLevelMaxBranches \
	-D__GNUC__ \
	$(INCLUDES) \
	$(C_DEFS) \
	--suppress='*:STM32_drivers/CMSIS/*' \
	$(SRCS_C)
	@echo "Cppcheck completed successfully"

format:
	@$(FORMAT) -i $(SRCS_C)
	@echo "Code formatted successfully"

format-check:
	@$(FORMAT) --dry-run --Werror $(SRCS_C)
	@echo "Format check passed"

full:
	$(MAKE) format
	$(MAKE) cppcheck
	$(MAKE) all

# unit tests on PC
TEST_CC    = gcc
TEST_FLAGS = -std=c11 -Wall -Wextra -Werror -I src/app -I tests/unity

test:
	@mkdir -p build/test
	$(TEST_CC) -std=c11 -I tests/unity -c tests/unity/unity.c -o build/test/unity.o
	$(TEST_CC) $(TEST_FLAGS) tests/test_pid.c src/app/pid.c build/test/unity.o -o build/test/test_pid
	$(TEST_CC) $(TEST_FLAGS) tests/test_cmd.c src/app/cmd.c src/app/checksum.c build/test/unity.o -o build/test/test_cmd
	$(TEST_CC) $(TEST_FLAGS) tests/test_heading.c src/app/heading.c build/test/unity.o -o build/test/test_heading
	$(TEST_CC) $(TEST_FLAGS) tests/test_steer.c src/app/steer.c build/test/unity.o -o build/test/test_steer
	$(TEST_CC) $(TEST_FLAGS) tests/test_checksum.c src/app/checksum.c build/test/unity.o -o build/test/test_checksum
	./build/test/test_pid
	./build/test/test_cmd
	./build/test/test_heading
	./build/test/test_steer
	./build/test/test_checksum

-include $(OBJS:.o=.d)

# shell command to get into container
# docker run --rm -it --user root -v "$(pwd)":/workspace -w /workspace pkazior0/stm32l476rg:latest /bin/bash