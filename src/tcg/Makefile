all: gate-pei.efi gate-dxe.efi measure-dxe.efi table-dxe.efi built/menu-ftpm.efi
gate-pei.efi: gate-pei.c
	clang --target=i386-unknown-windows -std=c11 -Oz -ffreestanding -fno-builtin -fno-stack-protector -mno-sse -mno-mmx -Wall -Wextra -Werror -c $< -o gate-pei.o
	lld-link /nologo /entry:entry /nodefaultlib /machine:x86 /Brepro /debug:none /safeseh:no /subsystem:efi_boot_service_driver /driver /merge:.rdata=.text /align:32 /filealign:32 /out:$@ gate-pei.o
gate-dxe.efi: gate-dxe.c
	clang --target=x86_64-unknown-windows -std=c11 -Oz -ffreestanding -fno-builtin -fno-stack-protector -mno-red-zone -mno-sse -Wall -Wextra -Werror -fno-asynchronous-unwind-tables -fno-unwind-tables -c $< -o gate-dxe.o
	lld-link /nologo /entry:efi_main /nodefaultlib /machine:x64 /Brepro /debug:none /subsystem:efi_boot_service_driver /driver /merge:.rdata=.text /align:32 /filealign:32 /out:$@ gate-dxe.o
measure-dxe.efi: measure-dxe.c
	clang --target=x86_64-unknown-windows -std=c11 -Oz -ffreestanding -fno-builtin -fno-stack-protector -mno-red-zone -mno-sse -Wall -Wextra -Werror -fno-asynchronous-unwind-tables -fno-unwind-tables -c $< -o measure-dxe.o
	lld-link /nologo /entry:efi_main /nodefaultlib /machine:x64 /Brepro /debug:none /subsystem:efi_boot_service_driver /driver /merge:.rdata=.text /align:32 /filealign:32 /out:$@ measure-dxe.o
table-dxe.efi: table-dxe.c
	clang --target=x86_64-unknown-windows -std=c11 -Oz -ffreestanding -fno-builtin -fno-stack-protector -mno-red-zone -mno-sse -Wall -Wextra -Werror -fno-asynchronous-unwind-tables -fno-unwind-tables -c $< -o table-dxe.o
	lld-link /nologo /entry:efi_main /nodefaultlib /machine:x64 /Brepro /debug:none /subsystem:efi_boot_service_driver /driver /merge:.rdata=.text /align:32 /filealign:32 /out:$@ table-dxe.o
built/screens.h: menu-ftpm.py
	python3 -I $< $@
built/menu-ftpm.efi: menu-ftpm.c built/screens.h ../sb/built/policy.h
	clang --target=x86_64-unknown-windows -std=c11 -O1 -ffreestanding -fno-builtin -fno-stack-protector -mno-red-zone -mno-sse -fshort-wchar -Wall -Wextra -Wno-unused-function -c $< -o menu-ftpm.o
	lld-link /nologo /entry:efi_main /nodefaultlib /machine:x64 /subsystem:efi_boot_service_driver /driver /align:32 /filealign:32 /out:$@ menu-ftpm.o
