BUILD_DIR = build
KERNEL_DIR = kernel
DRIVERS_DIR = drivers
FS_DIR = fs
CPU_DIR = cpu
LIBC_DIR = libc

ASM = nasm

QEMU = qemu-system-x86_64
GDB = gdb

CC = ./cross-tools/bin/i386-elf-gcc
CFLAGS := -Wall -Wextra -Werror
CFLAGS += -m32 -fno-stack-protector -nostdlib -ffreestanding
CFLAGS += -I$(KERNEL_DIR)
CFLAGS += -I$(DRIVERS_DIR)
CFLAGS += -I$(CPU_DIR)
CFLAGS += -I$(LIBC_DIR)
CFLAGS += -I$(FS_DIR)

LD = ./cross-tools/bin/i386-elf-ld
LD_SOURCES=./cross-tools/binutils.tar.gz
LD_BINARY = --oformat binary

DISK_IMAGE = ./drive/myimage.img

QEMUFLAGS := -drive file=$(DISK_IMAGE),index=0,if=none,format=raw,id=ata0 -device ide-hd,drive=ata0,bus=ide.0,unit=0,serial=TEST123,model=MyATA,ver=1.0
# Default files required by QEMUFLAGS. Override QEMUDEPS per target as needed.
QEMUDEPS := $(DISK_IMAGE)

KERNEL_SOURCES = $(wildcard $(KERNEL_DIR)/*.c)
KERNEL_OBJECTS = $(patsubst $(KERNEL_DIR)/%.c, build/$(KERNEL_DIR)/%.o, $(KERNEL_SOURCES))
DRIVERS_SOURCES = $(wildcard $(DRIVERS_DIR)/*.c)
DRIVERS_OBJECTS = $(patsubst $(DRIVERS_DIR)/%.c, build/$(DRIVERS_DIR)/%.o, $(DRIVERS_SOURCES))
FS_SOURCES = $(wildcard $(FS_DIR)/*.c)
FS_OBJECTS = $(patsubst $(FS_DIR)/%.c, build/$(FS_DIR)/%.o, $(FS_SOURCES))
LIBC_SOURCES = $(wildcard $(LIBC_DIR)/*.c)
LIBC_OBJECTS = $(patsubst $(LIBC_DIR)/%.c, build/$(LIBC_DIR)/%.o, $(LIBC_SOURCES))
CPU_SOURCES = $(wildcard $(CPU_DIR)/*.c)
CPU_OBJECTS = $(patsubst $(CPU_DIR)/%.c, build/$(CPU_DIR)/%.o, $(CPU_SOURCES))
CPU_ASM = $(wildcard $(CPU_DIR)/*.asm)
CPU_ASM_OBJECTS = $(patsubst $(CPU_DIR)/%.asm, build/$(CPU_DIR)/%.asm.o, $(CPU_ASM))
CPU_ASMFLAGS = -felf32 -i./$(CPU_DIR)/

MULTIBOOT_ASMFLAGS = -felf32 -i./$(KERNEL_DIR)/
MULTIBOOT_ASM = $(KERNEL_DIR)/multiboot.asm
MULTIBOOT_SRC = $(MULTIBOOT_ASM) \
				$(KERNEL_DIR)/32b_gdt.asm

INITRD_DIR=./initrd
INITRD_SOURCES=$(wildcard $(INITRD_DIR)/*)

MULTIBOOT_OBJ = $(BUILD_DIR)/multiboot.o

KERNEL = $(BUILD_DIR)/kernel.bin
KERNEL_SYMBOLS = $(BUILD_DIR)/kernel.elf
INITRD = $(BUILD_DIR)/os.initrd

ISO_DIR = $(BUILD_DIR)/iso
ISO_BOOTDIR = $(ISO_DIR)/boot
ISO_INITRD = $(ISO_DIR)/os.initrd
GRUBDIR = $(ISO_BOOTDIR)/grub
GRUB_CFG = $(GRUBDIR)/grub.cfg
ISO = $(BUILD_DIR)/os.iso

all: CFLAGS += -O
all: $(BUILD_DIR) $(KERNEL)

kernel: $(BUILD_DIR) $(KERNEL)
iso: $(BUILD_DIR) $(ISO)
initrd: $(INITRD)

#$(ISO): $(GRUB_CFG)
$(ISO): $(BUILD_DIR) $(GRUBDIR) $(KERNEL) $(ISO_INITRD)
	cp $(KERNEL) $(ISO_BOOTDIR)/os.bin
	cp grub.cfg $(GRUB_CFG)
	grub-mkrescue -o $@ $(ISO_DIR)

$(ISO_INITRD): $(INITRD)
	cp $(INITRD) $@

$(DISK_IMAGE):
	qemu-img create -f raw $@ 10M
	mkfs.ext2 $@

$(INITRD): $(INITRD_SOURCES)
	tar -b 1 --format=ustar -cf $@ $^

$(KERNEL): $(MULTIBOOT_OBJ) $(KERNEL_OBJECTS) $(DRIVERS_OBJECTS) $(CPU_OBJECTS) $(CPU_ASM_OBJECTS) $(LIBC_OBJECTS) $(FS_OBJECTS)
	$(CC) -T linker.ld -o $@ $(CFLAGS) $^ -lgcc

$(KERNEL_SYMBOLS): $(KERNEL)
	objcopy --only-keep-debug $(KERNEL) $@
	objcopy --strip-debug $(KERNEL)

$(MULTIBOOT_OBJ): $(MULTIBOOT_SRC)
	$(ASM) $(MULTIBOOT_ASMFLAGS) $(MULTIBOOT_ASM) -o $@

$(KERNEL_OBJECTS): $(BUILD_DIR)/$(KERNEL_DIR)/%.o : $(KERNEL_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(DRIVERS_OBJECTS): $(BUILD_DIR)/$(DRIVERS_DIR)/%.o : $(DRIVERS_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(FS_OBJECTS): $(BUILD_DIR)/$(FS_DIR)/%.o : $(FS_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(CPU_OBJECTS): $(BUILD_DIR)/$(CPU_DIR)/%.o : $(CPU_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(LIBC_OBJECTS): $(BUILD_DIR)/$(LIBC_DIR)/%.o : $(LIBC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(CPU_ASM_OBJECTS): $(BUILD_DIR)/$(CPU_DIR)%.asm.o : $(CPU_DIR)/%.asm
	$(ASM) $(CPU_ASMFLAGS) $< -o $@

multiboot: $(ISO) $(QEMUDEPS)
	$(QEMU) -cdrom $(ISO) $(QEMUFLAGS)

boot: $(BUILD_DIR) $(KERNEL) $(INITRD) $(QEMUDEPS)
	$(QEMU) -kernel  $(KERNEL) -initrd $(INITRD) $(QEMUFLAGS)

debug: CFLAGS += -g -DDEBUG
debug: MULTIBOOT_ASMFLAGS += -g
debug: CPU_ASMFLAGS += -g
debug: clean $(BUILD_DIR) $(KERNEL_SYMBOLS) $(INITRD) $(QEMUDEPS)
	$(QEMU) -kernel $(KERNEL) -initrd $(INITRD) $(QEMUFLAGS) -s -S &
	$(GDB) -ex "target remote localhost:1234" -ex "symbol-file $(KERNEL_SYMBOLS)"

$(GRUBDIR):
	@mkdir -p $(GRUBDIR)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)/$(KERNEL_DIR)
	@mkdir -p $(BUILD_DIR)/$(DRIVERS_DIR)
	@mkdir -p $(BUILD_DIR)/$(FS_DIR)
	@mkdir -p $(BUILD_DIR)/$(CPU_DIR)
	@mkdir -p $(BUILD_DIR)/$(LIBC_DIR)


tools: $(TOOLS)

$(TOOLS):
	@$(MAKE) -C cross-tools

reset: clean
	@$(MAKE) -C cross-tools reset

clean:
	rm -rf $(BUILD_DIR)

re: clean all
