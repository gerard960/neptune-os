CC = gcc
LD = ld

KCFLAGS = -std=c17 -O2 -Wall -Wextra -ffreestanding -fno-stack-protector \
          -fno-stack-check -fno-lto -fno-PIC -m64 -march=x86-64 \
          -mno-80387 -mno-mmx -mno-sse -mno-sse2 -mno-red-zone -mgeneral-regs-only \
          -mcmodel=kernel -Ikernel/include

KLDFLAGS = -nostdlib -static -z max-page-size=0x1000 -T kernel/linker.ld

KSRCS = kernel/src/main.c kernel/src/serial.c kernel/src/fb.c kernel/src/gdt.c kernel/src/idt.c kernel/src/shell.c kernel/src/pmm.c
KOBJS = $(KSRCS:.c=.o)

KERNEL_ELF = build/neptune.elf
ISO_IMAGE  = build/neptune.iso

all: $(ISO_IMAGE)

vendor/limine/limine-bios.sys:
	@rm -rf vendor/limine
	@MAJOR="$$(limine --version | head -n1 | grep -oE '[0-9]+' | head -n1)"; \
	REPO="https://codeberg.org/Limine/Limine.git"; \
	REF="$$(git ls-remote "$$REPO" "refs/*/*-binary" | awk -F/ '{print $$NF}' | grep -E "^v$$MAJOR(\.|x|-)" | sort -V | tail -n1)"; \
	if [ -z "$$REF" ]; then \
		REPO="https://github.com/limine-bootloader/limine.git"; \
		REF="$$(git ls-remote "$$REPO" "refs/*/*-binary" | awk -F/ '{print $$NF}' | grep -E "^v$$MAJOR(\.|x|-)" | sort -V | tail -n1)"; \
	fi; \
	if [ -z "$$REF" ]; then \
		REPO="https://codeberg.org/Limine/Limine.git"; \
		REF="$$(git ls-remote "$$REPO" "refs/*/*-binary" | awk -F/ '{print $$NF}' | sort -V | tail -n1)"; \
	fi; \
	echo "[limine] cloning $$REF from $$REPO..."; \
	git clone --depth=1 --branch="$$REF" "$$REPO" vendor/limine

$(KERNEL_ELF): $(KOBJS) kernel/linker.ld
	mkdir -p build
	$(LD) $(KLDFLAGS) $(KOBJS) -o $(KERNEL_ELF)

kernel/src/%.o: kernel/src/%.c
	$(CC) $(KCFLAGS) -c $< -o $@

$(ISO_IMAGE): $(KERNEL_ELF) vendor/limine/limine-bios.sys limine.conf
	rm -rf build/iso && mkdir -p build/iso/boot/limine build/iso/EFI/BOOT
	cp $(KERNEL_ELF) build/iso/boot/neptune.elf
	cp limine.conf build/iso/boot/limine/limine.conf
	cp vendor/limine/limine-bios.sys vendor/limine/limine-bios-cd.bin vendor/limine/limine-uefi-cd.bin build/iso/boot/limine/
	cp vendor/limine/BOOTX64.EFI build/iso/EFI/BOOT/
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus \
		-apm-block-size 2048 --efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		build/iso -o $(ISO_IMAGE) 2>/dev/null
	limine bios-install $(ISO_IMAGE)

run: $(ISO_IMAGE)
	qemu-system-x86_64 -cdrom $(ISO_IMAGE) -serial stdio -m 256M

clean:
	rm -rf $(KOBJS) build

.PHONY: all run clean
