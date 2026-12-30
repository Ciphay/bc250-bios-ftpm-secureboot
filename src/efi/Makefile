EFIFLAGS = --target=x86_64-unknown-windows -std=c11 -O2 -ffreestanding -fno-builtin -fno-stack-protector -mno-red-zone -mno-sse -Wall -Wextra -Werror
all: ftpm-module.efi
ssdt.h: gen-ssdt.py
	python3 -I $< > $@
ftpm-module.efi: ftpm-module.c ssdt.h efi.h
	clang $(EFIFLAGS) -Oz -DLIMIT=90 -fno-asynchronous-unwind-tables -fno-unwind-tables -c $< -o ftpm-module.o
	lld-link /nologo /entry:efi_main /nodefaultlib /machine:x64 /Brepro /debug:none /subsystem:efi_boot_service_driver /driver /merge:.rdata=.text /align:32 /filealign:32 /out:$@ ftpm-module.o
clean:
	rm -f *.o ssdt.h ftpm-module.efi
.PHONY: all clean
