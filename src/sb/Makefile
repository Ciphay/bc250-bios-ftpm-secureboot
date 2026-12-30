CFLAGS = --target=x86_64-unknown-windows -std=c11 -O1 -ffreestanding -fno-builtin -fno-stack-protector -mno-red-zone -mno-sse -fshort-wchar -Wall -Wextra -Wno-unused-function
all: built/selector.efi built/menu.efi built/defaults.efi built/video.efi
built/%.efi: %.c ../efi/efi.h built/policy.h built/screens.h
	clang $(CFLAGS) -c $< -o $*.o
	lld-link /nologo /entry:efi_main /nodefaultlib /machine:x64 /subsystem:efi_boot_service_driver /driver /align:32 /filealign:32 /out:$@ $*.o
clean:
	rm -f *.o built/selector.efi built/menu.efi built/defaults.efi built/video.efi
.PHONY: all clean
