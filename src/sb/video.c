#include "../efi/efi.h"
#ifdef TEST_BUILD
static VOID dbg_out(UINT8 c) { UINT8 s; do __asm__ volatile("inb %w1, %b0" : "=a"(s) : "Nd"(0x3fd)); while (!(s & 32)); __asm__ volatile("outb %b0, %w1" : : "a"(c), "Nd"(0x3f8)); }
static VOID dbg(const char *s) { while (*s) dbg_out((UINT8)*s++); }
#else
#define dbg(x)
#endif
typedef EFI_STATUS (EFIAPI *AUTH)(VOID *, VOID *, VOID *, UINTN, BOOLEAN);
typedef EFI_STATUS (EFIAPI *LOC)(const EFI_GUID *, VOID *, VOID **);
typedef EFI_STATUS (EFIAPI *HP)(EFI_HANDLE, const EFI_GUID *, VOID **);
typedef EFI_STATUS (EFIAPI *BH)(UINT32, const EFI_GUID *, VOID *, UINTN *, EFI_HANDLE **);
typedef EFI_STATUS (EFIAPI *RS)(VOID *, const EFI_GUID *, UINT8, UINTN, VOID **, UINTN *, UINT32 *);
static const EFI_GUID g_sec = { 0x94ab2f58, 0x1438, 0x4ef1, { 0x91, 0x52, 0x18, 0x94, 0x1a, 0x3a, 0x0e, 0x68 } };
static const EFI_GUID g_fv2 = { 0x220e73b6, 0x6bdb, 0x4413, { 0x84, 0x05, 0xb9, 0x74, 0xb1, 0x08, 0x61, 0x9a } };
static const EFI_GUID g_raw = { 0xa0327fe0, 0x1fda, 0x4e5b, { 0x90, 0x5d, 0xb5, 0x10, 0xc4, 0x5a, 0x61, 0xd0 } };
static const EFI_GUID g_sub = { 0xdfd5316f, 0xe5c0, 0x4e61, { 0x8b, 0xc6, 0x38, 0x76, 0xec, 0x6c, 0x20, 0x83 } };
static const EFI_GUID g_med = { 0x8c4c9a41, 0xbf56, 0x4627, { 0x9e, 0x0a, 0xc8, 0x38, 0x6d, 0x66, 0x11, 0x5c } };
static EFI_BOOT_SERVICES *BS; static AUTH before;
static int same(const VOID *a, const VOID *b, UINTN n) { const UINT8 *x = a, *y = b; while (n--) if (*x++ != *y++) return 0; return 1; }
static int is_ours(const VOID *b, UINTN n)
{
	EFI_HANDLE *h = 0; UINTN q = 0, i, k, z; VOID **f; UINT8 *d; UINT32 a; int ok = 0;
	if (!b || !n || ((BH)BS->LocateHandleBuffer)(2, &g_fv2, 0, &q, &h)) return 0;
	for (i = 0; i < q && !ok; i++) {
		if (((HP)BS->HandleProtocol)(h[i], &g_fv2, (VOID **)&f)) continue;
		for (k = 0; k < 16 && !ok; k++) {
			d = 0; z = 0; if (((RS)f[3])(f, &g_raw, 0x18, k, (VOID **)&d, &z, &a)) break;
			ok = z == n + 16 && same(d, &g_sub, 16) && same(d + 16, b, n); BS->FreePool(d);
		}
	}
	BS->FreePool(h); return ok;
}
typedef EFI_STATUS (EFIAPI *MEASURE)(BOOLEAN, const VOID *, UINTN, UINT64, UINT16, EFI_HANDLE, const VOID *);
static VOID record(const VOID *p, const UINT8 *b, UINTN n)
{
	VOID **t; UINT32 k = *(const UINT32 *)(b + 60); EFI_STATUS r;
	if (((LOC)BS->LocateProtocol)(&g_med, 0, (VOID **)&t)) { dbg("VIDEO no TPM\n"); return; }
	r = ((MEASURE)t[0])(0, b, n, *(const UINT64 *)(b + k + 48), *(const UINT16 *)(b + k + 0x5c), 0, p);
	dbg(r ? "VIDEO record failed\n" : "VIDEO recorded\n"); (void)r;
}
static EFI_STATUS EFIAPI authenticate(VOID *t, VOID *p, VOID *b, UINTN n, BOOLEAN s)
{
	EFI_STATUS r = before(t, p, b, n, s);
	if ((r == 0x800000000000000fULL || r == 0x800000000000001aULL) && is_ours(b, n)) { dbg("VIDEO recognized\n"); record(p, b, n); return 0; }
	return r;
}
EFI_STATUS EFIAPI efi_main(EFI_HANDLE self, EFI_SYSTEM_TABLE *st)
{
	VOID **s; EFI_STATUS r; (void)self; BS = st->BootServices;
	r = ((LOC)BS->LocateProtocol)(&g_sec, 0, (VOID **)&s); if (r) return r;
	before = (AUTH)s[0]; s[0] = (VOID *)authenticate; dbg("VIDEO ready\n"); return 0;
}
