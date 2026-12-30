#include "../efi/efi.h"
#include "built/screens.h"
#include "../sb/built/policy.h"
static EFI_SYSTEM_TABLE *S; static EFI_BOOT_SERVICES *BS; static VOID *hii;
#ifdef TEST_BUILD
static VOID dbg_out(UINT8 c) { UINT8 s; do __asm__ volatile("inb %w1, %b0" : "=a"(s) : "Nd"(0x3fd)); while (!(s & 32)); __asm__ volatile("outb %b0, %w1" : : "a"(c), "Nd"(0x3f8)); }
static VOID dbg(const char *s) { while (*s) dbg_out((UINT8)*s++); }
static VOID dbg_hex(UINT64 v) { int i, z = 0; for (i = 60; i >= 0; i -= 4) { int d = v >> i & 15; if (d || z || !i) { dbg_out("0123456789abcdef"[d]); z = 1; } } dbg_out(' '); }
#define PORT 0x70
#define SLOT 0x68
#else
#define dbg(x)
#define dbg_hex(x)
#define PORT 0x72
#define SLOT 0xe8
#endif
#define BAD_PARAM 0x8000000000000002ULL
#define UNSUPPORTED 0x8000000000000003ULL
#define NOT_FOUND 0x800000000000000eULL
#define SIZE sizeof(policy)
#define ERASE 0x29
static const EFI_GUID g_db = { 0xef9fc172, 0xa1b2, 0x4693, { 0xb3, 0x27, 0x6d, 0x32, 0xfc, 0x41, 0x60, 0x42 } };
static const EFI_GUID g_ca = { 0x330d4706, 0xf2a0, 0x4e4f, { 0xa3, 0x69, 0xb6, 0x6f, 0xa8, 0xd5, 0x43, 0x85 } };
static const EFI_GUID g_dp = { 0x09576e91, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } };
static const EFI_GUID g_str = { 0x0fd96974, 0x23aa, 0x4cdc, { 0xb9, 0xcb, 0x98, 0xd1, 0x77, 0x50, 0x32, 0x2a } };
static const EFI_GUID g_routing = { 0x587e72d7, 0xcc50, 0x4f79, { 0x82, 0x09, 0xca, 0x29, 0x1f, 0xc1, 0xa1, 0x0f } };
static const EFI_GUID g_msg = { 0x8a91b1e1, 0x56c7, 0x4adc, { 0xab, 0xeb, 0x1c, 0x2c, 0xa1, 0x72, 0x9e, 0xff } };
static const EFI_GUID g_tpm = { 0x607f766c, 0x7455, 0x42be, { 0x93, 0x0b, 0xe4, 0xd7, 0x6d, 0xb2, 0x72, 0x0f } };
static const EFI_GUID owner = { 0xec87d643, 0xeba4, 0x4bb5, { 0xa1, 0xe5, 0x3f, 0x3e, 0x36, 0xb2, 0x0d, 0xa9 } };
static UINT8 path[] = { 1, 4, 20, 0, 0x52, 0x3a, 0x1f, 0x6d, 0x47, 0x8c, 0x0b, 0x4e, 0x9b, 0x36, 0xbc, 0x25, 0x0f, 0x7a, 0x00, 0x2a, 0x7f, 0xff, 4, 0 };
typedef EFI_STATUS (EFIAPI *GV)(const CHAR16 *, const EFI_GUID *, UINT32 *, UINTN *, VOID *);
typedef EFI_STATUS (EFIAPI *SV)(const CHAR16 *, const EFI_GUID *, UINT32, UINTN, const VOID *);
typedef EFI_STATUS (EFIAPI *LOC)(const EFI_GUID *, VOID *, VOID **);
#define GET ((GV)*(VOID **)((UINT8 *)S->RuntimeServices + 0x48))
#define SET ((SV)*(VOID **)((UINT8 *)S->RuntimeServices + 0x58))
#define LOCATE(g, p) ((LOC)BS->LocateProtocol)(g, 0, (VOID **)(p))
static VOID wr(UINT8 i, UINT8 v) { __asm__ volatile("outb %b0, %w1" :: "a"(i), "d"(PORT)); __asm__ volatile("outb %b0, %w1" :: "a"(v), "d"(PORT + 1)); }
static UINT8 rd(UINT8 i) { UINT8 v; __asm__ volatile("outb %b0, %w1" :: "a"(i), "d"(PORT)); __asm__ volatile("inb %w1, %b0" : "=a"(v) : "d"(PORT + 1)); return v; }
static int boot_count(VOID) { UINT8 n = rd(SLOT + 2); return rd(SLOT) == 'T' && rd(SLOT + 1) == 'C' && rd(SLOT + 3) == (UINT8)~n ? n : -1; }
static VOID reset_counter(VOID) { wr(SLOT + 2, 0); wr(SLOT + 3, 0xff); wr(SLOT, 'T'); wr(SLOT + 1, 'C'); }
static VOID reset_counters(VOID) { int n = boot_count(); if (n > 0 && n <= 6) reset_counter(); }
static UINT32 be(const UINT8 *p) { return (UINT32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static VOID current(UINT8 *b)
{
	UINT8 v[SIZE]; UINTN z = sizeof(v); EFI_STATUS r = GET(L"TpmBc", &owner, 0, &z, v);
	b[0] = 0; b[1] = 1;
	if (r) return;
	if (z == SIZE) { b[0] = boot_count() == 0x7f; b[1] = v[ERASE] == 1; }
	else if (z == 1) { b[0] = 1; b[1] = v[0] == 1; }
}
static EFI_STATUS store(const UINT8 *b)
{
	UINT8 v[SIZE], c; UINTN z = sizeof(v), i; EFI_STATUS r;
	if (b[0]) { c = b[1]; return SET(L"TpmBc", &owner, 7, 1, &c); }
	r = GET(L"TpmBc", &owner, 0, &z, v);
	if (r || z != SIZE) for (i = 0; i < SIZE; i++) ((volatile UINT8 *)v)[i] = policy[i];
	v[ERASE] = b[1];
	r = SET(L"TpmBc", &owner, 7, SIZE, v);
	if (!r && (boot_count() < 0 || boot_count() >= 6)) reset_counter();
	return r;
}
static VOID **routing(VOID) { static VOID **r; if (!r && LOCATE(&g_routing, &r)) r = 0; return r; }
static EFI_STATUS EFIAPI extract(VOID *t, CHAR16 *q, CHAR16 **p, CHAR16 **r)
{
	typedef EFI_STATUS (EFIAPI *BC)(VOID *, CHAR16 *, UINT8 *, UINTN, CHAR16 **, CHAR16 **); UINT8 b[2]; VOID **c = routing(); (void)t;
	if (!p || !r) return BAD_PARAM;
	*p = q; if (!q || !c) return NOT_FOUND;
	current(b); return ((BC)c[3])(c, q, b, 2, r, p);
}
static EFI_STATUS EFIAPI route(VOID *t, CHAR16 *q, CHAR16 **p)
{
	typedef EFI_STATUS (EFIAPI *CB)(VOID *, CHAR16 *, UINT8 *, UINTN *, CHAR16 **); UINT8 a[2], b[2]; VOID **c = routing(); UINTN z = 2; EFI_STATUS r; (void)t;
	reset_counters();
	if (!p) return BAD_PARAM;
	*p = q; if (!q || !c) return NOT_FOUND;
	current(a); b[0] = a[0]; b[1] = a[1];
	r = ((CB)c[4])(c, q, b, &z, p); if (r) return r;
	if (b[0] > 1 || b[1] > 1) return BAD_PARAM;
	if (a[0] == b[0] && a[1] == b[1]) return 0;
	r = store(b); dbg("FTPM saved "); dbg_hex(b[0]); dbg_hex(b[1]); dbg_hex(r); dbg("\n"); return r;
}
static UINT8 box(const CHAR16 *a, const CHAR16 *b, UINT8 kind)
{
	typedef EFI_STATUS (EFIAPI *MB)(const CHAR16 *, const CHAR16 *, UINT8, UINT8 *); VOID **m; UINT8 v = 1;
	if (LOCATE(&g_msg, &m) || ((MB)m[4])(a, b, kind, &v)) return 1;
	return v;
}
static EFI_STATUS send(const UINT8 *c, UINT32 n, UINT8 *r, UINT32 m)
{
	typedef EFI_STATUS (EFIAPI *SC)(VOID *, UINT32, const UINT8 *, UINT32, UINT8 *); VOID **t; UINT32 i; EFI_STATUS e;
	for (i = 0; i < m; i++) ((volatile UINT8 *)r)[i] = 0;
	if (LOCATE(&g_tpm, &t)) return NOT_FOUND;
	e = ((SC)t[3])(t, n, c, m, r); if (e) return e;
	return r[0] != 0x80 || be(r + 2) < 10 || be(r + 2) > m ? 0x8000000000000007ULL : 0;
}
static int value(UINT32 which, UINT32 *v, UINT32 n)
{
	UINT8 c[22] = { 0x80, 1, 0, 0, 0, 22, 0, 0, 1, 0x7a, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0 }, r[256]; UINT32 i, k, q, t = 0;
	c[16] = (UINT8)(which >> 8); c[17] = (UINT8)which; c[21] = (UINT8)n;
	for (i = 0; i < n; i++) ((volatile UINT32 *)v)[i] = 0;
	if (n > 16 || send(c, 22, r, sizeof(r)) || be(r + 6) || be(r + 2) < 19) return 0;
	k = be(r + 15); if (k > 16 || be(r + 2) < 19 + 8 * k) return 0;
	for (i = 0; i < k; i++) { q = be(r + 19 + 8 * i) - which; if (q < n) { v[q] = be(r + 23 + 8 * i); t++; } }
	return t == n;
}
static CHAR16 *put_text(CHAR16 *o, const CHAR16 *s) { while (*s) *o++ = *s++; *o = 0; return o; }
static CHAR16 *num(CHAR16 *o, UINT32 v) { CHAR16 d[12]; int i = 0; do d[i++] = '0' + v % 10; while (v /= 10); while (i) *o++ = d[--i]; *o = 0; return o; }
static VOID banks(CHAR16 *o, UINT32 b)
{
	static const CHAR16 *const n[] = { L"SHA-1", L"SHA256", L"SHA384", L"SHA512", L"SM3_256" }; int i, k = 0;
	*o = 0; for (i = 0; i < 5; i++) if (b >> i & 1) { if (k++) *o++ = ','; o = put_text(o, n[i]); }
	if (!k) put_text(o, L"N/A");
}
static VOID set_text(UINT16 id, const CHAR16 *s)
{
	typedef EFI_STATUS (EFIAPI *SS)(VOID *, VOID *, UINT16, const char *, const CHAR16 *, VOID *); VOID **t;
	if (!LOCATE(&g_str, &t)) ((SS)t[2])(t, hii, id, "en-US", s, 0);
}
static VOID refresh(VOID)
{
	typedef EFI_STATUS (EFIAPI *GC)(VOID *, VOID *); VOID **t; UINT64 cap[8]; UINT8 *c = (UINT8 *)cap; UINT32 v[8], i; CHAR16 l[64], *o; int present;
	for (i = 0; i < 8; i++) ((volatile UINT64 *)cap)[i] = 0;
	c[0] = 36; present = !LOCATE(&g_tpm, &t) && !((GC)t[0])(t, cap) && c[16];
	set_text(T_FOUND, present ? L"TPM 2.0 Device Found" : L"NO Security Device Found");
	banks(l, present ? *(UINT32 *)(c + 32) : 0); set_text(T_ACTIVE, l);
	banks(l, present ? *(UINT32 *)(c + 8) : 0); set_text(T_AVAILABLE, l);
	if (!present || !value(0x105, v, 8)) { set_text(T_VENDOR, L"N/A"); set_text(T_VERSION, L"N/A"); dbg("FTPM no data\n"); return; }
	for (i = 0, o = l; i < 4; i++) { UINT8 k = (UINT8)(v[0] >> (24 - 8 * i)); if (k >= 32 && k < 127) *o++ = k; }
	*o = 0; set_text(T_VENDOR, *l ? l : L"N/A");
	o = num(l, v[6] >> 16); *o++ = '.'; o = num(o, v[6] & 0xffff); *o++ = '.'; o = num(o, v[7] >> 16); *o++ = '.'; num(o, v[7] & 0xffff); set_text(T_VERSION, l);
	dbg("FTPM data "); dbg_hex(v[0]); dbg_hex(v[6]); dbg_hex(v[7]); dbg("\n");
}
static int clear_tpm(VOID)
{
	UINT8 c[27] = { 0x80, 2, 0, 0, 0, 27, 0, 0, 1, 0x26, 0x40, 0, 0, 0x0c, 0, 0, 0, 9, 0x40, 0, 0, 9, 0, 0, 0, 0, 0 }, r[64]; UINT32 v; EFI_STATUS e;
	e = send(c, 27, r, sizeof(r)); dbg("FTPM clear platform "); dbg_hex(e); dbg_hex(be(r + 6)); dbg("\n");
	if (e) return 0;
	if (!be(r + 6)) return 1;
	if (!value(0x200, &v, 1) || v & 0x304) return 0;
	c[13] = 0x0a; e = send(c, 27, r, sizeof(r)); dbg("FTPM clear lockout "); dbg_hex(e); dbg_hex(be(r + 6)); dbg("\n");
	return !e && !be(r + 6);
}
static EFI_STATUS EFIAPI callback(VOID *t, UINTN a, UINT16 q, UINT8 tp, UINT8 *v, UINTN *r)
{
	VOID *p; (void)t; (void)v; if (r) *r = 0;
	if (a == 3) { refresh(); return 0; }
	if (a != (tp == 0xc ? 0 : 1)) return UNSUPPORTED;
	reset_counters(); dbg("FTPM call "); dbg_hex(q); dbg("\n");
	if (q != 0x102) return 0;
	if (LOCATE(&g_tpm, &p)) { box(L"TPM Clear", L"NO Security Device Found", 1); return 0; }
	if (box(L"TPM Clear", L"WARNING: All keys stored in the TPM\r\nwill be lost, and access to data\r\nencrypted by these keys.\r\nDo you want to proceed?", 3)) return 0;
	if (clear_tpm()) box(L"Success", L"The TPM was cleared. Restart the system", 1);
	else box(L"Failed", L"The TPM was not cleared", 1);
	return 0;
}
static VOID *access[] = { extract, route, callback };
EFI_STATUS EFIAPI efi_main(EFI_HANDLE self, EFI_SYSTEM_TABLE *st)
{
	typedef EFI_STATUS (EFIAPI *IP)(EFI_HANDLE *, const EFI_GUID *, UINT32, VOID *); typedef EFI_STATUS (EFIAPI *NP)(VOID *, VOID *, EFI_HANDLE, VOID **); VOID **db; EFI_HANDLE h = 0; EFI_STATUS r;
	(void)self; S = st; BS = st->BootServices;
	r = LOCATE(&g_db, &db); if (r) return r;
	r = ((IP)BS->InstallProtocolInterface)(&h, &g_dp, 0, path); if (r) return r;
	r = ((IP)BS->InstallProtocolInterface)(&h, &g_ca, 0, access); if (r) return r;
	r = ((NP)db[0])(db, packages, h, &hii); dbg("FTPM ready "); dbg_hex(r); dbg("\n"); return r;
}
