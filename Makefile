CC := gcc

TARGET := aarch64

BUILD := build

KERNEL := $(BUILD)/netos.elf

CFLAGS := \
    -std=gnu11 \
    -O2 \
    -Wall \
    -Wextra \
    -Werror \
    -ffreestanding \
    -fno-builtin \
    -fno-stack-protector \
    -fno-pic \
    -fno-pie \
    -fno-unwind-tables \
    -fno-asynchronous-unwind-tables \
    -mgeneral-regs-only \
    -mcpu=cortex-a53 \
    -Iinclude

ASFLAGS := \
    -mcpu=cortex-a53

LDFLAGS := -nostdlib -static -no-pie -Wl,-z,max-page-size=4096 -Wl,-T,linker.ld -Wl,--build-id=none -Wl,-Map=build/netos.map

C_SOURCES := \
    kernel/main.c \
    kernel/panic.c \
    kernel/log.c \
    kernel/printf.c \
    kernel/string.c \
    kernel/tests/string_test.c \
    kernel/cpu.c \
    kernel/exception.c \
    drivers/uart/pl011.c \
    drivers/interrupt/gicv2.c \
    drivers/interrupt/interrupt.c \
    drivers/timer/timer.c \
    mm/memory_map.c \
    mm/pmm.c \
    mm/mmu.c \
    mm/heap.c \
    devicetree/fdt.c \
    kernel/number.c \
    kernel/tests/number_test.c

ASM_SOURCES := \
    boot/entry.S \
    boot/vectors.S

OBJECTS := \
    $(patsubst %.c,$(BUILD)/%.o,$(C_SOURCES)) \
    $(patsubst %.S,$(BUILD)/%.o,$(ASM_SOURCES))

.PHONY: all clean run inspect check debug

all: $(KERNEL)

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "[CC] $<"
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.S
	@mkdir -p $(dir $@)
	@echo "[AS] $<"
	$(CC) $(ASFLAGS) -c $< -o $@

$(KERNEL): $(OBJECTS) linker.ld
	@echo "[LD] Linking NetOS kernel"
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS)
	@echo "[OK] NetOS kernel built successfully"

clean:
	@echo "[CLEAN] Removing previous build"
	rm -rf $(BUILD)

check: $(KERNEL)
	@echo "========== NETOS ELF VERIFICATION =========="
	file $(KERNEL)
	readelf -h $(KERNEL)
	@echo "========== KERNEL ENTRY POINT =========="
	readelf -h $(KERNEL) | grep "Entry point"
	@echo "========== KERNEL SYMBOLS =========="
	nm $(KERNEL) | grep -E '_start|kernel_main|exception_vectors'

inspect: $(KERNEL)
	@echo "========== ELF PROGRAM HEADERS =========="
	readelf -l $(KERNEL)
	@echo "========== ELF SECTIONS =========="
	readelf -S $(KERNEL)
	@echo "========== KERNEL MEMORY MAP =========="
	cat $(BUILD)/netos.map

run: $(KERNEL)
	qemu-system-aarch64 \
		-machine virt,secure=off,virtualization=on,gic-version=2 \
		-cpu cortex-a53 \
		-smp 1 \
		-m 512M \
		-display none \
		-monitor none \
		-serial stdio \
		-no-reboot \
		-no-shutdown \
		-kernel $(KERNEL)

debug: $(KERNEL)
	qemu-system-aarch64 \
		-machine virt,secure=off,virtualization=on,gic-version=2 \
		-cpu cortex-a53 \
		-smp 1 \
		-m 512M \
		-display none \
		-monitor none \
		-serial stdio \
		-no-reboot \
		-no-shutdown \
		-S \
		-s \
		-kernel $(KERNEL)
