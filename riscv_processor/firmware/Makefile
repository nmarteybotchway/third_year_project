CLANG ?= clang
LLVM_OBJCOPY ?= llvm-objcopy
PYTHON ?= python3
BUILD_DIR ?= build

.PHONY: hex
hex:
	@test -n "$(C_FILE)" || { echo "Usage: make hex C_FILE=path/to/program.c" >&2; exit 2; }
	mkdir -p "$(BUILD_DIR)"
	$(CLANG) --target=riscv32-unknown-elf -march=rv32im -mabi=ilp32 \
	    -O2 -ffreestanding -nostdlib -fuse-ld=lld -Wl,-T,bootloader/bootloader.ld \
	    -I. start.S uart.c "$(C_FILE)" -o "$(BUILD_DIR)/program.elf"
	$(LLVM_OBJCOPY) -O binary "$(BUILD_DIR)/program.elf" "$(BUILD_DIR)/program.bin"
	$(PYTHON) bin_to_hex.py "$(BUILD_DIR)/program.bin" "$(BUILD_DIR)/program.hex"
