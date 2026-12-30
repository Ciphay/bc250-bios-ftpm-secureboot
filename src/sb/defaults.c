#include "../efi/efi.h"
#include "built/policy.h"
#ifdef TEST_BUILD
static VOID dbg_out(UINT8 c) { UINT8 s; do __asm__ volatile("inb %w1, %b0" : "=a"(s) : "Nd"(0x3fd)); while (!(s & 32)); __asm__ volatile("outb %b0, %w1" : : "a"(c), "Nd"(0x3f8)); }
static VOID dbg(const char *s) { while (*s) dbg_out((UINT8)*s++); }
static VOID dbg_hex(UINT64 v) { int i, z = 0; for (i = 60; i >= 0; i -= 4) { int d = v >> i & 15; if (d || z || !i) { dbg_out("0123456789abcdef"[d]); z = 1; } } dbg_out(' '); }
#else
#define dbg(x)
#define dbg_hex(x)
#endif
#ifndef PORT
#define PORT 0x72
#define SLOT 0xe8
#endif
static VOID wr(UINT8 i, UINT8 v) { __asm__ volatile("outb %b0, %w1" :: "a"(i), "d"(PORT)); __asm__ volatile("outb %b0, %w1" :: "a"(v), "d"(PORT + 1)); }
static UINT8 rd(UINT8 i) { UINT8 v; __asm__ volatile("outb %b0, %w1" :: "a"(i), "d"(PORT)); __asm__ volatile("inb %w1, %b0" : "=a"(v) : "d"(PORT + 1)); return v; }
static const EFI_GUID owner = { 0xec87d643, 0xeba4, 0x4bb5, { 0xa1, 0xe5, 0x3f, 0x3e, 0x36, 0xb2, 0x0d, 0xa9 } };
typedef EFI_STATUS (EFIAPI *GV)(const CHAR16 *, const EFI_GUID *, UINT32 *, UINTN *, VOID *);
typedef EFI_STATUS (EFIAPI *SV)(const CHAR16 *, const EFI_GUID *, UINT32, UINTN, const VOID *);
EFI_STATUS EFIAPI efi_main(EFI_HANDLE self, EFI_SYSTEM_TABLE *st)
{
	GV get_var = (GV)*(VOID **)((UINT8 *)st->RuntimeServices + 0x48);
	SV write_var = (SV)*(VOID **)((UINT8 *)st->RuntimeServices + 0x58);
	UINT8 v[sizeof(policy)];
	UINTN z = sizeof(v);
	EFI_STATUS r = get_var(L"TpmBc", &owner, 0, &z, v);
	(void)self;
	if (r == EFI_NOT_FOUND) {
		r = write_var(L"TpmBc", &owner, 7, sizeof(policy), policy);
		dbg(r ? "DEFAULTS failed\n" : "DEFAULTS saved\n");
	}
	if (!r && (rd(SLOT) != 'T' || rd(SLOT + 1) != 'C' || rd(SLOT + 3) != (UINT8)~rd(SLOT + 2))) {
		wr(SLOT + 2, 0);
		wr(SLOT + 3, 0xff);
		wr(SLOT, 'T');
		wr(SLOT + 1, 'C');
		dbg("DEFAULTS marked\n");
	}
	dbg("DEFAULTS end "); dbg_hex(r); dbg_hex(rd(SLOT)); dbg_hex(rd(SLOT + 1)); dbg_hex(rd(SLOT + 2)); dbg_hex(rd(SLOT + 3)); dbg("\n");
	return EFI_UNSUPPORTED;
}
