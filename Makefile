
# ============================================================
# NetOS Build Configuration
# ============================================================

CC := gcc

ARCH ?= aarch64
CPU ?= cortex-a53

BUILD_ROOT ?= build
BUILD_MODE ?= release

BUILD := $(BUILD_ROOT)/$(BUILD_MODE)
KERNEL := $(BUILD)/netos.elf

QEMU ?= qemu-system-aarch64
QEMU_MEMORY ?= 512M
QEMU_CPUS ?= 1

# ============================================================
# Architecture Validation
# ============================================================

ifneq ($(ARCH),aarch64)
    $(error Unsupported ARCH '$(ARCH)'. NetOS currently supports aarch64)
endif

# ============================================================
# Build Mode Configuration
# ============================================================

ifeq ($(BUILD_MODE),release)
    OPTIMIZATION := -O2
    DEBUG_FLAGS :=
    NETOS_DEBUG := 0
    NETOS_LOG_LEVEL := 2
else ifeq ($(BUILD_MODE),debug)
    OPTIMIZATION := -O0
    DEBUG_FLAGS := -g3
    NETOS_DEBUG := 1
    NETOS_LOG_LEVEL := 0
else
    $(error Invalid BUILD_MODE '$(BUILD_MODE)'. Use release or debug)
endif

# ============================================================
# Compiler Configuration
# ============================================================

CFLAGS := \
    -std=gnu11 \
    $(OPTIMIZATION) \
    $(DEBUG_FLAGS) \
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
    -mcpu=$(CPU) \
    -mno-outline-atomics
    -DNETOS_DEBUG=$(NETOS_DEBUG) \
    -DNETOS_LOG_LEVEL=$(NETOS_LOG_LEVEL) \
    -MMD \
    -MP \
    -Iinclude

ASFLAGS := \
    -mcpu=$(CPU)+nolse \
    $(DEBUG_FLAGS)

LDFLAGS := \
    -nostdlib \
    -static \
    -no-pie \
    -Wl,-z,max-page-size=4096 \
    -Wl,-T,linker.ld \
    -Wl,--build-id=none \
    -Wl,-Map=$(BUILD)/netos.map

# ============================================================
# Source Files
# ============================================================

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
    kernel/tests/number_test.c \
    kernel/tests/atomic_test.c \
    kernel/tests/spinlock_test.c \
    kernel/tests/mutex_test.c
ASM_SOURCES := \
    boot/entry.S \
    boot/vectors.S

C_OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(C_SOURCES))
ASM_OBJECTS := $(patsubst %.S,$(BUILD)/%.o,$(ASM_SOURCES))

OBJECTS := $(C_OBJECTS) $(ASM_OBJECTS)
DEPS := $(C_OBJECTS:.o=.d)

# ============================================================
# Build Targets
# ============================================================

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

# ============================================================
# Cleanup
# ============================================================

clean:
	@echo "[CLEAN] Removing previous builds"
	rm -rf $(BUILD_ROOT)

# ============================================================
# Verification
# ============================================================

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

# ============================================================
# QEMU Execution
# ============================================================

run: $(KERNEL)
	$(QEMU) \
		-machine virt,secure=off,virtualization=on,gic-version=2 \
		-cpu $(CPU) \
		-smp $(QEMU_CPUS) \
		-m $(QEMU_MEMORY) \
		-display none \
		-monitor none \
		-serial stdio \
		-no-reboot \
		-no-shutdown \
		-kernel $(KERNEL)

debug: $(KERNEL)
	$(QEMU) \
		-machine virt,secure=off,virtualization=on,gic-version=2 \
		-cpu $(CPU) \
		-smp $(QEMU_CPUS) \
		-m $(QEMU_MEMORY) \
		-display none \
		-monitor none \
		-serial stdio \
		-no-reboot \
		-no-shutdown \
		-S \
		-s \
		-kernel $(KERNEL)

# ============================================================
# Automatic Header Dependencies
# ============================================================

-include $(DEPS)
