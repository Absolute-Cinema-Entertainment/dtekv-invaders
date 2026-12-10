# Modified to let board support files be in the `lib/time4riscv` directory and to avoid removing everything ending in `.txt` including the readme.

SRC_DIR ?= ./
TARGET_DIR ?= ./target
SOURCES ?= $(shell find $(SRC_DIR) -name '*.c' -or -name '*.S')
OBJECTS ?= $(addsuffix .o, $(basename $(notdir $(SOURCES))))
LINKER ?= $(SRC_DIR)lib/time4riscv/dtekv-script.lds

TOOLCHAIN ?= riscv32-unknown-elf-
CFLAGS ?= -Wall -nostdlib -O3 -mabi=ilp32 -march=rv32imzicsr -fno-builtin

.PHONY: build
build: clean main.bin clear

main.elf:
	# rm -f src/sprites.c
	# (cd dtekv-sprite-packer && cargo run ../sprites ../src/sprites.c -w "w_")
	$(TOOLCHAIN)gcc -c $(OBJ_DIR) $(CFLAGS) $(SOURCES)
	$(TOOLCHAIN)ld -o $@ -T $(LINKER) $(filter-out boot.o, $(OBJECTS)) lib/time4riscv/softfloat.a

main.bin: main.elf
	mkdir -p $(TARGET_DIR)/assembly
	$(TOOLCHAIN)objcopy --output-target binary $< $(TARGET_DIR)/$@
	$(TOOLCHAIN)objdump -D $< > $(TARGET_DIR)/assembly/$<.txt

.PHONY: clean
clean:
	rm -f *.o main.bin main.elf main.elf.txt

TOOL_DIR ?= ./tools
.PHONY: run
run: main.bin
	make -C $(TOOL_DIR) "FILE_TO_RUN=$(CURDIR)/$<"

.PHONY: clear
clear:
	rm -f *.o main.elf main.elf.txt
