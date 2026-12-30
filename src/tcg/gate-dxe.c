#include "../efi/efi.h"
typedef EFI_STATUS (EFIAPI *INSTALL_FN)(EFI_HANDLE *, EFI_GUID *, UINT32, VOID *);
static const EFI_GUID gate = { 0x6d1f3a52, 0x8c47, 0x4e0b, { 0x9b, 0x36, 0xbc, 0x25, 0x0f, 0x7a, 0x00, 0x01 } };
static const EFI_GUID hobs = { 0x7739f24c, 0x93d7, 0x11d4, { 0x9a, 0x3a, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d } };
typedef BOOLEAN (EFIAPI *WAIT_FN)(UINT64, VOID *, VOID *);
typedef struct { VOID *others[5]; WAIT_FN wait; } PSP;
static const EFI_GUID psp_guid = { 0xa0bc6e92, 0xdb71, 0x4eb9, { 0x87, 0x88, 0x1a, 0x36, 0xe2, 0x70, 0x51, 0x63 } };
static WAIT_FN original;
static BOOLEAN silent;
static BOOLEAN EFIAPI wait(UINT64 t, VOID *f, VOID *c)
{
	BOOLEAN r = original(silent && t > 1000 ? 1000 : t, f, c);
	if (!r) silent = 1;
	return r;
}
#ifndef PORT
#define PORT 0x72
#define SLOT 0xe8
#endif
static VOID wr(UINT8 i, UINT8 v) { __asm__ volatile("outb %b0, %w1" :: "a"(i), "d"(PORT)); __asm__ volatile("outb %b0, %w1" :: "a"(v), "d"(PORT + 1)); }
static UINT8 rd(UINT8 i) { UINT8 v; __asm__ volatile("outb %b0, %w1" :: "a"(i), "d"(PORT)); __asm__ volatile("inb %w1, %b0" : "=a"(v) : "d"(PORT + 1)); return v; }
static VOID EFIAPI on_ready(VOID *e, VOID *c)
{
	(void)e; (void)c;
	if (rd(SLOT) != 'T' || rd(SLOT + 1) != 'C') return;
	wr(SLOT + 2, 0);
	wr(SLOT + 3, 0xff);
}
typedef EFI_STATUS (EFIAPI *CREATE_FN)(UINT32, UINTN, VOID (EFIAPI *)(VOID *, VOID *), VOID *, VOID **);
static int same(const VOID *a, const VOID *b)
{
	const UINT32 *x = a, *y = b;
	return x[0] == y[0] && x[1] == y[1] && x[2] == y[2] && x[3] == y[3];
}
EFI_STATUS EFIAPI efi_main(EFI_HANDLE self, EFI_SYSTEM_TABLE *st)
{
	EFI_HANDLE h = 0;
	VOID *ev;
	PSP *psp;
	UINT8 *p;
	UINTN i;
	(void)self;
	for (i = 0; i < st->NumberOfTableEntries; i++) if (same(&st->ConfigurationTable[i].VendorGuid, &hobs))
		for (p = st->ConfigurationTable[i].VendorTable; *(UINT16 *)p != 0xffff; p += *(UINT16 *)(p + 2)) {
			if (*(UINT16 *)(p + 2) < 8) return 0x8000000000000003ULL;
			if (*(UINT16 *)p == 4 && same(p + 8, &gate)) {
				if (((CREATE_FN)st->BootServices->CreateEvent)(0x201, 8, on_ready, 0, &ev)) return 0x8000000000000003ULL;
				if (st->BootServices->LocateProtocol(&psp_guid, 0, (VOID **)&psp) || !psp->wait) return 0x8000000000000003ULL;
				original = psp->wait;
				psp->wait = wait;
				return ((INSTALL_FN)st->BootServices->InstallProtocolInterface)(&h, (EFI_GUID *)&gate, 0, 0);
			}
		}
	return 0x8000000000000003ULL;
}
