#include "../efi/efi.h"
#ifdef TEST_BUILD
static volatile UINT8 *const slot = (volatile UINT8 *)0x10020000;
static VOID wr(UINT8 i, UINT8 v) { slot[i] = v; }
static UINT8 rd(UINT8 i) { return slot[i]; }
static VOID dbg_out(UINT8 c) { UINT8 s; do __asm__ volatile("inb %w1, %b0" : "=a"(s) : "Nd"(0x3fd)); while (!(s & 32)); __asm__ volatile("outb %b0, %w1" : : "a"(c), "Nd"(0x3f8)); }
static VOID dbg(const char *s) { while (*s) dbg_out((UINT8)*s++); }
#else
#define dbg(x)
static VOID wr(UINT8 i, UINT8 v) { __asm__ volatile("outb %b0, %w1" :: "a"((UINT8)(0xec + i)), "d"(0x72)); __asm__ volatile("outb %b0, %w1" :: "a"(v), "d"(0x73)); }
static UINT8 rd(UINT8 i) { UINT8 v; __asm__ volatile("outb %b0, %w1" :: "a"((UINT8)(0xec + i)), "d"(0x72)); __asm__ volatile("inb %w1, %b0" : "=a"(v) : "d"(0x73)); return v; }
#endif
typedef EFI_STATUS (EFIAPI *INSTALL_FN)(EFI_HANDLE *, EFI_GUID *, UINT32, VOID *);
typedef EFI_STATUS (EFIAPI *CREATE_FN)(UINT32, UINTN, VOID (EFIAPI *)(VOID *, VOID *), VOID *, VOID **);
static EFI_GUID old_guid = { 0x6d1f3a52, 0x8c47, 0x4e0b, { 0x9b, 0x36, 0xbc, 0x25, 0x0f, 0x7a, 0x00, 0x10 } };
static EFI_GUID new_guid = { 0x6d1f3a52, 0x8c47, 0x4e0b, { 0x9b, 0x36, 0xbc, 0x25, 0x0f, 0x7a, 0x00, 0x11 } };
static int valid(VOID) { UINT8 n = rd(2); return rd(0) == 'S' && rd(1) == 'B' && rd(3) == (UINT8)~n && (n & 0x7f) < 6; }
static VOID EFIAPI on_ready(VOID *e, VOID *c)
{
	(void)e; (void)c;
	if (rd(0) != 'S' || rd(1) != 'B' || !(rd(2) & 0x80) || rd(3) != (UINT8)~rd(2)) return;
	wr(2, 0x80);
	wr(3, 0x7f);
}
typedef EFI_STATUS (EFIAPI *GET_FN)(EFI_HANDLE, const EFI_GUID *, VOID **);
typedef EFI_STATUS (EFIAPI *LOAD_FN)(BOOLEAN, EFI_HANDLE, VOID *, VOID *, UINTN, EFI_HANDLE *);
typedef EFI_STATUS (EFIAPI *START_FN)(EFI_HANDLE, UINTN *, CHAR16 **);
static const EFI_GUID g_img = { 0x5b1b31a1, 0x9562, 0x11d2, { 0x8e, 0x3f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } };
static const EFI_GUID g_path = { 0x09576e91, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } };
static const EFI_GUID file_guid[2] = { { 0x6d1f3a52, 0x8c47, 0x4e0b, { 0x9b, 0x36, 0xbc, 0x25, 0x0f, 0x7a, 0x00, 0x20 } }, { 0x6d1f3a52, 0x8c47, 0x4e0b, { 0x9b, 0x36, 0xbc, 0x25, 0x0f, 0x7a, 0x00, 0x21 } } };
static EFI_STATUS load(EFI_BOOT_SERVICES *b, EFI_HANDLE self, int q)
{
	UINT8 c[128];
	const UINT8 *g = (const UINT8 *)&file_guid[q];
	VOID **img;
	UINT8 *p;
	EFI_HANDLE h = 0;
	UINTN n = 0, t, i;
	EFI_STATUS r = ((GET_FN)b->HandleProtocol)(self, &g_img, (VOID **)&img);
	if (r) return r;
	r = ((GET_FN)b->HandleProtocol)(img[3], &g_path, (VOID **)&p);
	if (r) return r;
	while (p[n] != 0x7f) {
		t = p[n + 2] | p[n + 3] << 8;
		if (t < 4 || n + t > 96) return 0x8000000000000005ULL;
		for (i = 0; i < t; i++) ((volatile UINT8 *)c)[n + i] = p[n + i];
		n += t;
	}
	c[n] = 4; c[n + 1] = 6; c[n + 2] = 20; c[n + 3] = 0;
	for (i = 0; i < 16; i++) ((volatile UINT8 *)c)[n + 4 + i] = g[i];
	c[n + 20] = 0x7f; c[n + 21] = 0xff; c[n + 22] = 4; c[n + 23] = 0;
	r = ((LOAD_FN)b->LoadImage)(0, self, c, 0, 0, &h);
	if (r) return r;
	r = ((START_FN)b->StartImage)(h, 0, 0);
	return r;
}
EFI_STATUS EFIAPI efi_main(EFI_HANDLE self, EFI_SYSTEM_TABLE *st)
{
	EFI_BOOT_SERVICES *b = st->BootServices;
	EFI_HANDLE h = 0;
	VOID *ev = 0;
	UINT8 n;
	int use_new = 0;
	EFI_STATUS r;
	if (rd(0) != 'S' || rd(1) != 'B' || rd(3) != (UINT8)~rd(2)) {
		wr(2, 0x80);
		wr(3, 0x7f);
		wr(0, 'S');
		wr(1, 'B');
	}
	if (valid()) {
		n = rd(2) + 1;
		wr(2, n);
		wr(3, (UINT8)~n);
		use_new = rd(2) == n && rd(3) == (UINT8)~n && !((CREATE_FN)b->CreateEvent)(0x201, 8, on_ready, 0, &ev);
	}
	if (use_new && load(b, self, 1)) use_new = 0;
	r = use_new ? 0 : load(b, self, 0);
	dbg(use_new ? "SELECT new\n" : r ? "SELECT FAILED\n" : "SELECT old\n");
	((INSTALL_FN)b->InstallProtocolInterface)(&h, use_new ? &new_guid : &old_guid, 0, 0);
	return r;
}
