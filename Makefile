NAME := kernel.bin
ISO  := kfs.iso

CC     := i686-elf-gcc
LD     := i686-elf-ld
AS     := nasm
GRUB   := i686-elf-grub-file
MKISO  := i686-elf-grub-mkrescue
QEMU   := qemu-system-i386

SRC_DIR   := src
INC_DIR   := include
# Screen geometry: 80 columns, 25 rows (8x16 font) or 50 rows (8x8 font).
VGA_WIDTH  := 80
VGA_HEIGHT := 50

BUILD_DIR := build
ISO_DIR   := $(BUILD_DIR)/iso

CFLAGS := \
	-std=gnu11 \
	-I$(INC_DIR) \
	-DVGA_WIDTH=$(VGA_WIDTH) \
	-DVGA_HEIGHT=$(VGA_HEIGHT) \
	-O2 \
	-ffreestanding \
	-fno-builtin \
	-fno-stack-protector \
	-fno-pie \
	-nostdlib \
	-nodefaultlibs \
	-Wall \
	-Wextra \
	-Werror \
	-MMD \
	-MP

ASFLAGS := -f elf32

LDFLAGS := \
	-m elf_i386 \
	-T linker.ld \
	-nostdlib

C_SOURCES   := $(shell find $(SRC_DIR) -name '*.c')
ASM_SOURCES := $(shell find $(SRC_DIR) -name '*.asm')

OBJECTS := \
	$(ASM_SOURCES:$(SRC_DIR)/%.asm=$(BUILD_DIR)/%.o) \
	$(C_SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

DEPS := $(C_SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.d)

.PHONY: all check iso run debug clean fclean re

all: $(NAME)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.asm
	mkdir -p $(@D)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(NAME): $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

check: $(NAME)
	$(GRUB) --is-x86-multiboot $(NAME)
	@echo "Valid Multiboot kernel"

iso: check grub.cfg
	mkdir -p $(ISO_DIR)/boot/grub
	cp $(NAME) $(ISO_DIR)/boot/$(NAME)
	cp grub.cfg $(ISO_DIR)/boot/grub/grub.cfg
	$(MKISO) -o $(ISO) $(ISO_DIR)

run: iso
	$(QEMU) \
		-cdrom $(ISO) \
		-no-reboot \
		-no-shutdown

debug: iso
	$(QEMU) \
		-cdrom $(ISO) \
		-no-reboot \
		-no-shutdown \
		-s \
		-S

clean:
	rm -rf $(BUILD_DIR)

fclean: clean
	rm -f $(NAME) $(ISO)

re: fclean all

-include $(DEPS)
