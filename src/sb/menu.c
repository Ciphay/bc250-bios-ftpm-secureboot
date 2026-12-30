#include "../efi/efi.h"
#include "built/screens.h"
static EFI_SYSTEM_TABLE *S; static EFI_BOOT_SERVICES *BS;
#ifdef TEST_BUILD
static VOID dbg_out(UINT8 c) { UINT8 s; do __asm__ volatile("inb %w1, %b0" : "=a"(s) : "Nd"(0x3fd)); while (!(s & 32)); __asm__ volatile("outb %b0, %w1" : : "a"(c), "Nd"(0x3f8)); }
static VOID dbg(const char *s) { while (*s) dbg_out((UINT8)*s++); }
static VOID dbg_hex(UINT64 v) { int i, z = 0; for (i = 60; i >= 0; i -= 4) { int d = v >> i & 15; if (d || z || !i) { dbg_out("0123456789abcdef"[d]); z = 1; } } dbg_out(' '); }
static VOID dbg_wide(const CHAR16 *s) { int i; for (i = 0; s && s[i] && i < 200; i++) dbg_out((UINT8)s[i]); }
#else
#define dbg(x)
#define dbg_hex(x)
#define dbg_wide(x)
#endif
#define BAD_PARAM 0x8000000000000002ULL
#define NOT_FOUND 0x800000000000000eULL
static const EFI_GUID g_db = { 0xef9fc172, 0xa1b2, 0x4693, { 0xb3, 0x27, 0x6d, 0x32, 0xfc, 0x41, 0x60, 0x42 } };
static const EFI_GUID g_ca = { 0x330d4706, 0xf2a0, 0x4e4f, { 0xa3, 0x69, 0xb6, 0x6f, 0xa8, 0xd5, 0x43, 0x85 } };
static const EFI_GUID g_dp = { 0x09576e91, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } };
static UINT8 path[] = { 1, 4, 20, 0, 0x52, 0x7d, 0x0f, 0x6b, 0xc1, 0x93, 0x0a, 0x4e, 0xa7, 0xd4, 0x2f, 0x5b, 0x8c, 0x3e, 0x9a, 0x71, 0x7f, 0xff, 4, 0 };
static const EFI_GUID g_str = { 0x0fd96974, 0x23aa, 0x4cdc, { 0xb9, 0xcb, 0x98, 0xd1, 0x77, 0x50, 0x32, 0x2a } };
static const EFI_GUID g_routing = { 0x587e72d7, 0xcc50, 0x4f79, { 0x82, 0x09, 0xca, 0x29, 0x1f, 0xc1, 0xa1, 0x0f } };
static const EFI_GUID g_msg = { 0x8a91b1e1, 0x56c7, 0x4adc, { 0xab, 0xeb, 0x1c, 0x2c, 0xa1, 0x72, 0x9e, 0xff } };
static const EFI_GUID g_fv2 = { 0x220e73b6, 0x6bdb, 0x4413, { 0x84, 0x05, 0xb9, 0x74, 0xb1, 0x08, 0x61, 0x9a } };
static const EFI_GUID g_efi = { 0x8be4df61, 0x93ca, 0x11d2, { 0xaa, 0x0d, 0x00, 0xe0, 0x98, 0x03, 0x2b, 0x8c } };
static const EFI_GUID g_bnc = { 0xd719b2cb, 0x3d3a, 0x4596, { 0xa3, 0xbc, 0xda, 0xd0, 0x0e, 0x67, 0x65, 0x6f } };
static const EFI_GUID g_set = { 0x7b59104a, 0xc00d, 0x4158, { 0x87, 0xff, 0xf0, 0x4d, 0x63, 0x96, 0xa9, 0x15 } };
static const EFI_GUID g_sys = { 0xe770bb69, 0xbcb4, 0x4d04, { 0x9e, 0x97, 0x23, 0xff, 0x94, 0x56, 0xfe, 0xac } };
#define NC 6
static const struct { CHAR16 n[4]; const EFI_GUID *g; EFI_GUID file_guid; const CHAR16 *t; } keys[NC] = {
	{ L"dbx", &g_bnc, { 0x9d7a05e9, 0xf740, 0x44c3, { 0x85, 0x8b, 0x75, 0x58, 0x6a, 0x8f, 0x9c, 0x8e } }, L"Forbidden  Signatures" },
	{ L"dbt", &g_bnc, { 0xc246fbbf, 0xf75c, 0x43f7, { 0x88, 0xa6, 0xb5, 0xfd, 0x0c, 0xf1, 0xdb, 0x7f } }, L"Authorized TimeStamps" },
	{ L"dbr", &g_bnc, { 0x5f7ce43d, 0x565a, 0x4420, { 0xb4, 0xf8, 0x22, 0xec, 0xa7, 0x24, 0x57, 0x55 } }, L"OsRecovery Signatures" },
	{ L"db", &g_bnc, { 0xfbf95065, 0x427f, 0x47b3, { 0x80, 0x77, 0xd1, 0x3c, 0x60, 0x71, 0x09, 0x98 } }, L"Authorized Signatures" },
	{ L"KEK", &g_efi, { 0x9fe7de69, 0x0aea, 0x470a, { 0xb5, 0x0a, 0x13, 0x98, 0x13, 0x64, 0x91, 0x89 } }, L"Key Exchange Keys" },
	{ L"PK", &g_efi, { 0xcc0f8a3f, 0x3dea, 0x4376, { 0x96, 0x79, 0x54, 0x26, 0xba, 0x0a, 0x90, 0x7e } }, L"Platform Key(PK)" },
};
typedef EFI_STATUS (EFIAPI *GV)(const CHAR16 *, const EFI_GUID *, UINT32 *, UINTN *, VOID *);
typedef EFI_STATUS (EFIAPI *SV)(const CHAR16 *, const EFI_GUID *, UINT32, UINTN, const VOID *);
typedef EFI_STATUS (EFIAPI *LOC)(const EFI_GUID *, VOID *, VOID **);
#define GET ((GV)*(VOID **)((UINT8 *)S->RuntimeServices + 0x48))
#define SET ((SV)*(VOID **)((UINT8 *)S->RuntimeServices + 0x58))
static VOID *hii;
static UINTN size(int k) { UINTN z = 0; EFI_STATUS r = GET(keys[k].n, keys[k].g, 0, &z, 0); return r == 0x8000000000000005ULL ? z : 0; }
static UINT8 byte(const CHAR16 *n) { UINT8 v = 0; UINTN z = 1; if (GET(n, &g_efi, 0, &z, &v) || z != 1) return 0; return v; }
static UINTN read_props(int v, UINT8 *b)
{
	static const CHAR16 *const e[] = { L"VendorKeys", L"SetupMode", L"SecureBoot", L"AuditMode", L"DeployedMode" };
	UINTN z = 7; int i;
	for (i = 0; i < 8; i++) ((volatile UINT8 *)b)[i] = 0;
	if (v == 0) { z = 1; GET(L"SystemAccess", &g_sys, 0, &z, b); return 1; }
	if (v == 1) { if (GET(L"SecureBootSetup", &g_set, 0, &z, b)) for (i = 0; i < 8; i++) ((volatile UINT8 *)b)[i] = 0; return 7; }
	if (v == 2) { for (i = 0; i < NC; i++) b[i] = size(i) != 0; return 6; }
	z = 1; if (GET(e[v - 3], &g_efi, 0, &z, b) || z != 1) b[0] = v < 5; return 1;
}
static const CHAR16 *const names[] = { L"SystemAccess", L"SecureBootSetup", L"SecureVarPresent", L"VendorKeys", L"SetupMode", L"SecureBoot", L"AuditMode", L"DeployedMode" };
static int which(const CHAR16 *q)
{
	const CHAR16 *p, *n; int k, d; UINT32 c, x;
	for (p = q; p && *p; p++) if (p[0] == '&' && p[1] == 'N' && p[2] == 'A' && p[3] == 'M' && p[4] == 'E' && p[5] == '=') break;
	if (!p || !*p) return -1;
	for (p += 6, k = 0; k < 8; k++) for (n = names[k], q = p;; n++) {
		if (*q == '&' || !*q) { if (!*n) return k; break; }
		for (c = 0, d = 0; d < 4; d++, q++) { x = *q; if (x >= '0' && x <= '9') x -= '0'; else if ((x | 32) >= 'a' && (x | 32) <= 'f') x = (x | 32) - 'a' + 10; else return -1; c = c << 4 | x; }
		if (!*n || c != *n) break;
	}
	return -1;
}
static VOID **routing(VOID) { static VOID **r; if (!r && ((LOC)BS->LocateProtocol)(&g_routing, 0, (VOID **)&r)) r = 0; return r; }
static EFI_STATUS EFIAPI extract(VOID *t, CHAR16 *q, CHAR16 **p, CHAR16 **r)
{
	typedef EFI_STATUS (EFIAPI *BC)(VOID *, CHAR16 *, UINT8 *, UINTN, CHAR16 **, CHAR16 **); UINT8 b[8]; VOID **c = routing(); int v; (void)t;
	if (!p || !r) return BAD_PARAM;
	*p = q; if (!q || !c || (v = which(q)) < 0) return NOT_FOUND;
	return ((BC)c[3])(c, q, b, read_props(v, b), r, p);
}
static VOID reset_counters(VOID);
static EFI_STATUS EFIAPI route(VOID *t, CHAR16 *q, CHAR16 **p)
{
	typedef EFI_STATUS (EFIAPI *CB)(VOID *, CHAR16 *, UINT8 *, UINTN *, CHAR16 **); UINT8 b[8], a[8]; VOID **c = routing(); int v, i; UINTN z = 7; EFI_STATUS r; (void)t;
	reset_counters();
	if (!p) return BAD_PARAM;
	*p = q; if (!q || !c || (v = which(q)) < 0) return NOT_FOUND;
	if (v != 1) { while (**p) ++*p; return 0; }
	read_props(1, b); read_props(1, a); r = ((CB)c[4])(c, q, b, &z, p); if (r) return r;
	if (b[0] > 1 || b[1] > 1 || b[2] > 1) return BAD_PARAM;
	for (i = 0; i < 7; i++) if (a[i] != b[i]) { r = SET(L"SecureBootSetup", &g_set, 3, 7, b); dbg("MENU saved "); dbg_hex(b[0]); dbg_hex(b[1]); dbg_hex(b[2]); dbg_hex(r); dbg("\n"); return r; }
	return 0;
}
static UINT8 box(const CHAR16 *a, const CHAR16 *b, UINT8 kind)
{
	typedef EFI_STATUS (EFIAPI *MB)(const CHAR16 *, const CHAR16 *, UINT8, UINT8 *); VOID **m; UINT8 v = 1;
	if (((LOC)BS->LocateProtocol)(&g_msg, 0, (VOID **)&m)) return 1;
	if (((MB)m[4])(a, b, kind, &v)) return 1;
	return v;
}
static EFI_STATUS erase_key(int k) { EFI_STATUS r; if (!size(k)) return 0; r = SET(keys[k].n, keys[k].g, 0, 0, 0); return r == NOT_FOUND ? 0 : r; }
static EFI_STATUS load_factory(int k)
{
	typedef EFI_STATUS (EFIAPI *RS)(VOID *, const EFI_GUID *, UINT8, UINTN, VOID **, UINTN *, UINT32 *); typedef EFI_STATUS (EFIAPI *BH)(UINT32, const EFI_GUID *, VOID *, UINTN *, EFI_HANDLE **);
	typedef EFI_STATUS (EFIAPI *HP)(EFI_HANDLE, const EFI_GUID *, VOID **); EFI_HANDLE *h = 0; UINTN n = 0, i, z = 0; VOID **f, *d = 0; UINT32 a; EFI_STATUS r = NOT_FOUND;
	if (((BH)BS->LocateHandleBuffer)(2, &g_fv2, 0, &n, &h)) return NOT_FOUND;
	for (i = 0; i < n && r; i++) if (!((HP)BS->HandleProtocol)(h[i], &g_fv2, (VOID **)&f)) { d = 0; z = 0; r = ((RS)f[3])(f, &keys[k].file_guid, 0x19, 0, &d, &z, &a); }
	BS->FreePool(h); if (r) return NOT_FOUND;
	r = erase_key(k); if (!r) r = SET(keys[k].n, keys[k].g, 0x27, z, d); BS->FreePool(d); dbg("MENU factory "); dbg_hex(k); dbg_hex(z); dbg_hex(r); dbg("\n"); return r;
}
static EFI_STATUS all_keys(int restore) { int k; EFI_STATUS r, u = 0; for (k = 0; k < NC; k++) { r = restore ? load_factory(k) : erase_key(k); if (r == NOT_FOUND && restore) r = k < 3 && k ? erase_key(k) : r; if (r) u = r; } return u; }
static CHAR16 *put(CHAR16 *o, const CHAR16 *s, int n) { while (*s) { *o++ = *s++; n--; } while (n-- > 0) *o++ = ' '; return o; }
static CHAR16 *num(CHAR16 *o, UINTN v, int n) { CHAR16 d[12]; int i = 0; do d[i++] = '0' + v % 10; while (v /= 10); for (n -= i; n > 0; n--) *o++ = ' '; while (i) *o++ = d[--i]; return o; }
static UINT8 area[65536];
static UINT8 template[16384];
static const CHAR16 *origin(int k, const UINT8 *p, UINTN n)
{
	CHAR16 c[12], *w = put(c, keys[k].n, 0); UINTN z = sizeof(template), i, a; if (!n) return L"No Keys";
	w = put(w, L"Default", 0); *w = 0; if (GET(c, &g_efi, 0, &z, template) || z < 28) return L"Custom";
	if (z == n) { for (i = 0; i < n && p[i] == template[i]; i++) { } if (i == n) return L"Default"; }
	a = *(UINT32 *)(template + 16); if (a > z) return L"Custom";
	for (UINTN o = 0; o + 28 <= n;) { UINT32 q = *(UINT32 *)(p + o + 16); if (q < 28 || q > n - o) break; if (q == a) { for (i = 0; i < a && p[o + i] == template[i]; i++) { } if (i == a) return L"Mixed"; } o += q; }
	return L"Custom";
}
static VOID refresh_table(VOID)
{
	typedef EFI_STATUS (EFIAPI *SS)(VOID *, VOID *, UINT16, const char *, const CHAR16 *, VOID *); VOID **t; int k; if (((LOC)BS->LocateProtocol)(&g_str, 0, (VOID **)&t)) return;
	for (k = 0; k < NC; k++) {
		CHAR16 l[80], *o; UINTN z = sizeof(area), p, n = 0; int j = NC - 1 - k; static const UINT8 order[NC] = { 5, 4, 3, 0, 1, 2 }; j = order[k];
		if (GET(keys[j].n, keys[j].g, 0, &z, area)) z = 0;
		for (p = 0; p + 28 <= z;) { UINT32 a = *(UINT32 *)(area + p + 16), c = *(UINT32 *)(area + p + 20), e = *(UINT32 *)(area + p + 24); if (a < 28 || a > z - p || c > a - 28 || !e) break; n += (a - 28 - c) / e; p += a; }
		o = put(l, keys[j].t, 21); *o++ = '|'; o = num(o, z, 5); *o++ = '|'; o = num(o, n, 5); o = put(o, L"| ", 0); o = put(o, origin(j, area, z), 0); *o = 0;
		((SS)t[2])(t, hii, rows[k], "en-US", l, 0);
	}
}
typedef EFI_STATUS (EFIAPI *SSTR)(VOID *, VOID *, UINT16, const char *, const CHAR16 *, VOID *);
typedef EFI_STATUS (EFIAPI *LIST_FN)(VOID *, UINT16, UINT16, VOID *, UINT16, UINT16 *);
typedef EFI_STATUS (EFIAPI *OPEN_FN)(VOID *, VOID **, const CHAR16 *, UINT64, UINT64);
typedef EFI_STATUS (EFIAPI *READ_FN)(VOID *, UINTN *, VOID *);
typedef EFI_STATUS (EFIAPI *CLOSE_FN)(VOID *);
typedef EFI_STATUS (EFIAPI *SEEK_FN)(VOID *, UINT64);
typedef EFI_STATUS (EFIAPI *INFO)(VOID *, const EFI_GUID *, UINTN *, VOID *);
typedef EFI_STATUS (EFIAPI *ALLOC_FN)(UINT32, UINTN, VOID **);
typedef EFI_STATUS (EFIAPI *FREE_FN)(VOID *);
static const EFI_GUID g_sfs = { 0x964e5b22, 0x6459, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } };
static const EFI_GUID g_inf = { 0x09576e92, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } };
static const EFI_GUID g_ifs = { 0x09576e93, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } };
static const EFI_GUID g_x509 = { 0xa5c059a1, 0x94e4, 0x4aa7, { 0x87, 0xb5, 0xab, 0x15, 0x5c, 0x2b, 0xf0, 0x72 } };
static const EFI_GUID g_s256 = { 0xc1c41626, 0x504c, 0x4092, { 0xac, 0xa9, 0x41, 0xf9, 0x36, 0x93, 0x43, 0x28 } };
static const EFI_GUID g_p7 = { 0x4aafd29d, 0x68df, 0x49ee, { 0x8a, 0xa9, 0x34, 0x7d, 0x37, 0x56, 0x65, 0xa7 } };
static const EFI_GUID g_owner = { 0x6d1f3a52, 0x8c47, 0x4e0b, { 0x9b, 0x36, 0xbc, 0x25, 0x0f, 0x7a, 0x00, 0x31 } };
#define INVALID 0x8000000000000002ULL
#define UNSUPPORTED 0x8000000000000003ULL
#define NO_MEM 0x8000000000000009ULL
#define CANCELLED 0x8000000000000015ULL
#define LM 64
#define PER_PAGE 56
#define NAME_MAX 128
static VOID *alloc_mem(UINTN n) { VOID *p = 0; return ((ALLOC_FN)BS->AllocatePool)(4, n ? n : 1, &p) ? 0 : p; }
static VOID free_mem(VOID *p) { if (p) ((FREE_FN)BS->FreePool)(p); }
static VOID copy_mem(VOID *d, const VOID *o, UINTN n) { volatile UINT8 *a = d; const UINT8 *b = o; while (n--) *a++ = *b++; }
static int same(const VOID *a, const VOID *b, UINTN n) { const UINT8 *x = a, *y = b; while (n--) if (*x++ != *y++) return 0; return 1; }
static UINT32 u32(const UINT8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (UINT32)p[3] << 24; }
static UINT32 u16(const UINT8 *p) { return p[0] | p[1] << 8; }
static VOID set_text(UINT16 id, const CHAR16 *s) { VOID **t; if (!((LOC)BS->LocateProtocol)(&g_str, 0, (VOID **)&t)) ((SSTR)t[2])(t, hii, id, "en-US", s, 0); }
static UINT8 options[LM][40];
static int show_list(const CHAR16 *t, int n)
{
	VOID **m; UINT16 s = 0; int i; EFI_STATUS r;
	if (n < 1 || n > LM || ((LOC)BS->LocateProtocol)(&g_msg, 0, (VOID **)&m)) return -1;
	set_text(title, t); for (i = 0; i < (int)sizeof(options); i++) ((volatile UINT8 *)options)[i] = 0;
	for (i = 0; i < n; i++) *(UINT16 *)options[i] = list0 + i;
	r = ((LIST_FN)m[13])(hii, title, 0, options, n, &s); dbg("MENU list "); dbg_hex(n); dbg_hex(r); dbg_hex(s); dbg("\n");
	return r || s >= n ? -1 : s;
}
static CHAR16 file_path[1024];
typedef struct { UINT64 size; UINT8 dir; CHAR16 n[NAME_MAX]; } ENTRY;
static ENTRY *entries; static UINTN n_entries;
static EFI_STATUS open_path(VOID **fs, const CHAR16 *c, VOID ***f)
{
	VOID **root; EFI_STATUS r = ((EFI_STATUS (EFIAPI *)(VOID *, VOID **))fs[1])(fs, (VOID **)&root); if (r) return r;
	if (!*c) { *f = root; return 0; }
	r = ((OPEN_FN)root[1])(root, (VOID **)f, c, 1, 0); ((CLOSE_FN)root[2])(root); return r;
}
#define MAXENT 512
static int less(const ENTRY *a, const ENTRY *b)
{
	int i; if (a->dir != b->dir) return a->dir > b->dir;
	for (i = 0; i < NAME_MAX; i++) { CHAR16 x = a->n[i], y = b->n[i]; if (x >= 'A' && x <= 'Z') x |= 32; if (y >= 'A' && y <= 'Z') y |= 32; if (x != y) return x < y; if (!x) break; }
	return 0;
}
static EFI_STATUS read_dir(VOID **fs)
{
	static UINT64 b[136]; VOID **d; UINTN z, i, j; EFI_STATUS r = open_path(fs, file_path, &d); ENTRY e; const CHAR16 *n; if (r) return r;
	for (n_entries = 0; n_entries < MAXENT;) {
		z = sizeof(b); r = ((READ_FN)d[4])(d, &z, b); if (r || !z) break;
		if (z < 82) continue;
		n = (const CHAR16 *)((UINT8 *)b + 80); for (j = 0; j < (z - 80) / 2 && n[j]; j++) ;
		if (j >= NAME_MAX || j >= (z - 80) / 2 || (n[0] == '.' && (!n[1] || (n[1] == '.' && !n[2])))) continue;
		for (i = 0; i < NAME_MAX; i++) ((volatile CHAR16 *)e.n)[i] = i < j ? n[i] : 0;
		e.size = b[1]; e.dir = b[9] >> 4 & 1;
		for (i = n_entries++; i && less(&e, &entries[i - 1]); i--) copy_mem(&entries[i], &entries[i - 1], sizeof(e));
		copy_mem(&entries[i], &e, sizeof(e));
	}
	((CLOSE_FN)d[2])(d); return r;
}
static UINTN length(const CHAR16 *s) { UINTN n = 0; while (s[n]) n++; return n; }
static VOID set_line(int i, const CHAR16 *a, const CHAR16 *n, const CHAR16 *z)
{
	CHAR16 l[72]; int k = 0, m = 52; while (*a) l[k++] = *a++; while (*n && k < m) l[k++] = *n++; if (*n) { l[k++] = '.'; l[k++] = '.'; } while (*z && k < 70) l[k++] = *z++; l[k] = 0; set_text(list0 + i, l);
}
static EFI_STATUS read_all(VOID **fs, UINT8 **p, UINTN *n, UINTN max)
{
	static UINT64 b[136]; VOID **f; UINTN z = sizeof(b), t, q = 0; UINT8 *m; EFI_STATUS r = open_path(fs, file_path, &f); if (r) return r;
	r = ((INFO)f[8])(f, &g_inf, &z, b); if (!r && (!b[1] || b[1] > max)) r = UNSUPPORTED;
	if (!r) {
		if (!(m = alloc_mem(b[1]))) r = NO_MEM;
		else { while (q < b[1] && !r) { t = b[1] - q; r = ((READ_FN)f[4])(f, &t, m + q); if (!r && !t) r = 0x8000000000000007ULL; if (t > b[1] - q) r = 0x8000000000000007ULL; else q += t; } if (r) free_mem(m); else { *p = m; *n = q; } }
	}
	((CLOSE_FN)f[2])(f); return r;
}
typedef EFI_STATUS (EFIAPI *FIND_FN)(UINT32, const EFI_GUID *, VOID *, UINTN *, EFI_HANDLE **); typedef EFI_STATUS (EFIAPI *GET_FN)(EFI_HANDLE, const EFI_GUID *, VOID **);
static VOID connect_disks(VOID)
{
	static const EFI_GUID g_bio = { 0x964e5b21, 0x6459, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }; EFI_HANDLE *h = 0; UINTN n = 0, i;
	if (((FIND_FN)BS->LocateHandleBuffer)(2, &g_bio, 0, &n, &h)) return;
	for (i = 0; i < n; i++) ((EFI_STATUS (EFIAPI *)(EFI_HANDLE, VOID *, VOID *, BOOLEAN))BS->ConnectController)(h[i], 0, 0, 1);
	free_mem(h);
}
static EFI_STATUS pick_disk(VOID ***out_fs)
{
	static UINT64 b[136]; EFI_HANDLE *h = 0; UINTN nh = 0, i, k, z; VOID **fs, **root; int s; EFI_STATUS r; connect_disks(); r = ((FIND_FN)BS->LocateHandleBuffer)(2, &g_sfs, 0, &nh, &h);
	if (r || !nh) { box(L"File System", L"No Valid File System Available", 1); return CANCELLED; }
	for (i = 0, k = 0; i < nh && k < LM; i++) {
		CHAR16 m[32], d[16], *o; UINT64 mb = 0; const CHAR16 *v = L"";
		if (((GET_FN)BS->HandleProtocol)(h[i], &g_sfs, (VOID **)&fs)) fs = 0;
		z = sizeof(b) - 2; b[135] = 0; if (fs && !((EFI_STATUS (EFIAPI *)(VOID *, VOID **))fs[1])(fs, (VOID **)&root)) { if (!((INFO)root[8])(root, &g_ifs, &z, b) && z >= 38) { *(CHAR16 *)((UINT8 *)b + (z & ~1ULL)) = 0; mb = b[2] >> 20; v = (const CHAR16 *)((UINT8 *)b + 36); } ((CLOSE_FN)root[2])(root); }
		o = put(m, L"  (", 0); o = num(o, mb, 1); o = put(o, L" MB)", 0); *o = 0;
		o = put(d, L"Disk ", 0); o = num(o, i + 1, 1); o = put(o, L": ", 0); *o = 0; set_line(k++, d, v, m);
	}
	s = show_list(L"Select a File system", (int)k); if (s < 0) r = CANCELLED; else r = ((GET_FN)BS->HandleProtocol)(h[s], &g_sfs, (VOID **)out_fs);
	free_mem(h); return r;
}
static EFI_STATUS pick_file(const CHAR16 *t, UINT8 **p, UINTN *n, UINTN max)
{
	UINTN i, k, z, first; VOID **fs; int s, q, more; EFI_STATUS r; if (!(entries = alloc_mem(MAXENT * sizeof(ENTRY)))) return NO_MEM;
disks:
	r = pick_disk(&fs); if (r) goto done;
	file_path[0] = 0;
open_dir:
	r = read_dir(fs); if (r) goto done;
	first = 0;
page:
	q = 0; set_line(q++, L"<..>", L"", L"");
	for (i = first; i < n_entries && i < first + PER_PAGE; i++) {
		CHAR16 m[24], *o = m; if (!entries[i].dir) { o = put(m, L"  ", 0); o = num(o, entries[i].size, 1); } *o = 0;
		set_line(q++, entries[i].dir ? L"<DIR> " : L"      ", entries[i].n, m);
	}
	more = i < n_entries; if (more) set_line(q++, L"", L"Next page", L"");
	s = show_list(t, q); if (s < 0) { r = CANCELLED; goto done; }
	if (!s) { if (first) { first -= PER_PAGE; goto page; } i = length(file_path); if (!i) goto disks; while (i && file_path[--i] != '\\') { } file_path[i] = 0; goto open_dir; }
	if (more && s == q - 1) { first += PER_PAGE; goto page; }
	i = first + s - 1; k = length(file_path); z = length(entries[i].n);
	if (k + z + 2 > sizeof(file_path) / 2) { r = UNSUPPORTED; goto done; }
	file_path[k++] = '\\'; copy_mem(file_path + k, entries[i].n, z * 2 + 2);
	if (entries[i].dir) goto open_dir;
	dbg("MENU file "); dbg_wide(file_path); dbg("\n"); r = read_all(fs, p, n, max);
done:
	free_mem(entries); entries = 0; return r;
}
typedef struct { UINT32 h[8]; UINT64 n; UINT8 b[64]; } SHA;
static const UINT32 K[64] = { 0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
#define RD(x, n) ((x) >> (n) | (x) << (32 - (n)))
static VOID sha_block(SHA *s)
{
	UINT32 w[64], v[8], a, b; int i;
	for (i = 0; i < 16; i++) w[i] = (UINT32)s->b[4 * i] << 24 | s->b[4 * i + 1] << 16 | s->b[4 * i + 2] << 8 | s->b[4 * i + 3];
	for (; i < 64; i++) w[i] = w[i - 16] + (RD(w[i - 15], 7) ^ RD(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (RD(w[i - 2], 17) ^ RD(w[i - 2], 19) ^ w[i - 2] >> 10);
	for (i = 0; i < 8; i++) ((volatile UINT32 *)v)[i] = s->h[i];
	for (i = 0; i < 64; i++) {
		a = v[7] + (RD(v[4], 6) ^ RD(v[4], 11) ^ RD(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i]; b = (RD(v[0], 2) ^ RD(v[0], 13) ^ RD(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
		v[7] = v[6]; v[6] = v[5]; v[5] = v[4]; v[4] = v[3] + a; v[3] = v[2]; v[2] = v[1]; v[1] = v[0]; v[0] = a + b;
	}
	for (i = 0; i < 8; i++) s->h[i] += v[i];
}
static VOID add_sha(SHA *s, const UINT8 *p, UINTN n) { while (n--) { s->b[s->n++ & 63] = *p++; if (!(s->n & 63)) sha_block(s); } }
static VOID start_sha(SHA *s) { static const UINT32 i[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 }; copy_mem(s->h, i, 32); s->n = 0; }
static VOID finish_sha(SHA *s, UINT8 *o) { UINT64 t = s->n * 8; UINT8 c = 0x80; int i; add_sha(s, &c, 1); c = 0; while ((s->n & 63) != 56) add_sha(s, &c, 1); for (i = 7; i >= 0; i--) { c = (UINT8)(t >> i * 8); add_sha(s, &c, 1); } for (i = 0; i < 32; i++) o[i] = (UINT8)(s->h[i / 4] >> (24 - i % 4 * 8)); }
static EFI_STATUS image_hash(const UINT8 *p, UINTN n, UINT8 *o)
{
	SHA s; UINT32 e, op, ck, dir = 0, hz, i, j, ns, mg, st, cz = 0, x, y, u; UINT32 sel[96][2]; UINT64 q;
	if (n < 512 || p[0] != 'M' || p[1] != 'Z') return UNSUPPORTED;
	e = u32(p + 60); if (e > n - 264 || e < 64 || u32(p + e) != 0x4550) return UNSUPPORTED;
	ns = u16(p + e + 6); op = e + 24; st = op + u16(p + e + 20); mg = u16(p + op); ck = op + 64; hz = u32(p + op + 60);
	if (mg != 0x10b && mg != 0x20b) return UNSUPPORTED;
	i = mg == 0x20b ? op + 112 : op + 96; if (u32(p + i - 4) > 4) { dir = i + 32; cz = u32(p + dir + 4); if (cz && ((UINT64)u32(p + dir) + cz > n)) return UNSUPPORTED; }
	if (!ns || ns > 96 || (UINT64)st + 40 * ns > hz || hz > n || (dir ? dir + 8 : ck + 4) > hz) return UNSUPPORTED;
	start_sha(&s); add_sha(&s, p, ck); if (dir) { add_sha(&s, p + ck + 4, dir - ck - 4); add_sha(&s, p + dir + 8, hz - dir - 8); } else add_sha(&s, p + ck + 4, hz - ck - 4);
	for (i = 0, u = 0; i < ns; i++) { x = u32(p + st + 40 * i + 20); y = u32(p + st + 40 * i + 16); if (!y) continue; if ((UINT64)x + y > n) return UNSUPPORTED; for (j = u++; j && sel[j - 1][0] > x; j--) { sel[j][0] = sel[j - 1][0]; sel[j][1] = sel[j - 1][1]; } sel[j][0] = x; sel[j][1] = y; }
	for (q = hz, i = 0; i < u; i++) { add_sha(&s, p + sel[i][0], sel[i][1]); q += sel[i][1]; }
	if (n > q) { if (n - q < cz) return UNSUPPORTED; add_sha(&s, p + q, n - q - cz); }
	finish_sha(&s, o); return 0;
}
static VOID put_header(UINT8 *b)
{
	static const UINT8 c[24] = { 0xea, 7, 12, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 2, 0xf1, 0x0e }; copy_mem(b, c, 24); copy_mem(b + 24, &g_p7, 16);
}
static int list_ok(const UINT8 *p, UINTN n)
{
	UINTN o = 0; UINT32 a, c, e; if (n < 44) return 0;
	while (o < n) {
		if (n - o < 28) return 0;
		a = u32(p + o + 16); c = u32(p + o + 20); e = u32(p + o + 24);
		if (a < 28 || a > n - o || c > a - 28 || e < 17 || !(a - 28 - c) || (a - 28 - c) % e) return 0;
		if (same(p + o, &g_x509, 16) ? e < 60 || p[o + 28 + c + 16] != 0x30 || p[o + 28 + c + 17] != 0x82 : same(p + o, &g_s256, 16) && e != 48) return 0;
		o += a;
	}
	return 1;
}
static UINTN pem(const UINT8 *p, UINTN n, UINT8 *o)
{
	static const char m[] = "-----BEGIN CERTIFICATE-----"; UINTN i, k = 0; UINT32 v = 0; int c, q = 0;
	for (i = 0; i + sizeof(m) < n && !same(p + i, m, sizeof(m) - 1); i++) ;
	if (i + sizeof(m) >= n) return 0;
	for (i += sizeof(m) - 1; i < n && p[i] != '-'; i++) {
		c = p[i]; if (c == '=' || c == '\r' || c == '\n' || c == ' ') continue;
		c = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
		if (c < 0) return 0;
		v = v << 6 | c; if (++q == 4) { o[k++] = v >> 16; o[k++] = v >> 8; o[k++] = v; q = 0; v = 0; }
	}
	if (i >= n || q == 1) return 0;
	if (q == 2) o[k++] = v >> 4;
	if (q == 3) { o[k++] = v >> 10; o[k++] = v >> 2; }
	return k;
}
static int der(const UINT8 *p, UINTN n) { return n > 128 && p[0] == 0x30 && p[1] == 0x82 && (UINTN)(p[2] << 8 | p[3]) + 4 == n && p[4] == 0x30; }
static EFI_STATUS prepare(const UINT8 *p, UINTN n, UINT8 **o, UINTN *z)
{
	UINT8 *b; UINTN k; UINT32 w;
	if (n > 40 && u16(p + 20) == 0x200 && u16(p + 22) == 0xef1 && same(p + 24, &g_p7, 16)) {
		w = u32(p + 16); if (w < 24 || w > n - 16 || !list_ok(p + 16 + w, n - 16 - w)) return UNSUPPORTED;
		if (!(b = alloc_mem(n))) return NO_MEM;
		copy_mem(b, p, n); *o = b; *z = n; return 0;
	}
	if (!(b = alloc_mem(n + 84))) return NO_MEM;
	put_header(b);
	if (list_ok(p, n)) { copy_mem(b + 40, p, n); *o = b; *z = n + 40; return 0; }
	if (der(p, n)) { copy_mem(b + 84, p, n); k = n; } else k = pem(p, n, b + 84);
	if (!der(b + 84, k)) { free_mem(b); return UNSUPPORTED; }
	copy_mem(b + 40, &g_x509, 16); w = (UINT32)k + 44; copy_mem(b + 56, &w, 4); w = 0; copy_mem(b + 60, &w, 4); w = (UINT32)k + 16; copy_mem(b + 64, &w, 4); copy_mem(b + 68, &g_owner, 16);
	*o = b; *z = k + 84; return 0;
}
static EFI_STATUS swap(int k, const UINT8 *d, UINTN z)
{
	UINTN n = size(k); UINT8 *a = 0; EFI_STATUS r;
	if (n) { UINTN t = n; if (!(a = alloc_mem(n + 40))) return NO_MEM; put_header(a); r = GET(keys[k].n, keys[k].g, 0, &t, a + 40); if (r || t != n) { free_mem(a); return r ? r : UNSUPPORTED; } }
	r = erase_key(k); if (!r) { r = SET(keys[k].n, keys[k].g, 0x27, z, d); if (r && n) { EFI_STATUS v = SET(keys[k].n, keys[k].g, 0x27, n + 40, a); dbg("MENU restore "); dbg_hex(v); dbg("\n"); (void)v; } }
	free_mem(a); return r;
}
static EFI_STATUS from_image(const UINT8 *p, UINTN n, UINT8 **o, UINTN *z)
{
	UINT8 *b = alloc_mem(116); UINT32 w = 76; EFI_STATUS r; if (!b) return NO_MEM;
	r = image_hash(p, n, b + 84); if (r) { free_mem(b); return r; }
	put_header(b); copy_mem(b + 40, &g_s256, 16); copy_mem(b + 56, &w, 4); w = 0; copy_mem(b + 60, &w, 4); w = 48; copy_mem(b + 64, &w, 4); copy_mem(b + 68, &g_owner, 16); *o = b; *z = 116; return 0;
}
static VOID join_text(CHAR16 *o, const char *a, const CHAR16 *b, const char *c, const CHAR16 *d, const char *e, UINTN m)
{
	CHAR16 *f = o + m - 1; while (*a && o < f) *o++ = *a++; while (b && *b && o < f) *o++ = *b++; while (*c && o < f) *o++ = *c++; while (d && *d && o < f) *o++ = *d++; while (*e && o < f) *o++ = *e++; *o = 0;
}
static CHAR16 phrase[1400];
static EFI_STATUS enroll(int k, int append)
{
	UINT8 *p = 0, *d = 0; UINTN n = 0, z = 0; int f; EFI_STATUS r;
	if (!append) { join_text(phrase, "Press 'Yes' to load factory default '", keys[k].n, "'\r\n or 'No' to load it from a\r\n file on external media", 0, "", 1400); if (!box(append ? L"Append" : L"Update", phrase, 3)) return load_factory(k); }
	r = pick_file(L"Select File", &p, &n, 256 << 20); if (r) return r;
	set_text(list0, L"Public Key Certificate"); set_text(list0 + 1, L"Authenticated Variable"); set_text(list0 + 2, L"EFI PE/COFF Image");
	f = show_list(L"Input File Format", k == 0 || k == 3 ? 3 : 2); if (f < 0) { free_mem(p); return CANCELLED; }
	r = f == 2 ? from_image(p, n, &d, &z) : n > 1 << 20 || (n > 40 && u16(p + 20) == 0x200 && u16(p + 22) == 0xef1) != (f == 1) ? UNSUPPORTED : prepare(p, n, &d, &z); free_mem(p); if (r) return r;
	if (k == 5 && u32(d + 16 + u32(d + 16) + 16) != z - 16 - u32(d + 16)) { free_mem(d); return UNSUPPORTED; }
	join_text(phrase, "Confirm update of '", keys[k].n, "'\r\n with content from the file\r\n", file_path, "", 1400);
	if (box(append ? L"Append" : L"Update", phrase, 3)) r = CANCELLED;
	else r = append && size(k) ? SET(keys[k].n, keys[k].g, 0x67, z, d) : swap(k, d, z);
	free_mem(d); dbg("MENU enroll "); dbg_hex(k); dbg_hex(append); dbg_hex(z); dbg_hex(r); dbg("\n"); return r;
}
static EFI_STATUS enroll_image(VOID)
{
	UINT8 *p = 0, *d = 0; UINTN n = 0, z = 0; EFI_STATUS r = pick_file(L"Select File", &p, &n, 256 << 20); if (r) return r;
	r = from_image(p, n, &d, &z); free_mem(p); if (r) return r;
	join_text(phrase, "Confirm update of '", keys[3].n, "'\r\n with content from the file\r\n", file_path, "", 1400);
	if (box(L"Enroll Efi Image", phrase, 3)) r = CANCELLED; else r = SET(keys[3].n, keys[3].g, size(3) ? 0x67 : 0x27, z, d);
	dbg("MENU image "); dbg_hex(u32(d + 84)); dbg_hex(r); dbg("\n"); free_mem(d); return r;
}
static EFI_STATUS copy_key(int k, UINT8 **p, UINTN *n)
{
	UINT8 *a; UINTN t; EFI_STATUS r; *n = t = size(k); if (!t) return NOT_FOUND; if (!(a = alloc_mem(t + 40))) return NO_MEM;
	put_header(a); r = GET(keys[k].n, keys[k].g, 0, &t, a + 40); if (r || t != *n || !list_ok(a + 40, t)) { free_mem(a); return r ? r : UNSUPPORTED; }
	*p = a; return 0;
}
static VOID subject(const UINT8 *p, UINTN n, CHAR16 *o, int m)
{
	UINTN i; int k = 0, v = 0; const UINT8 *a = 0; UINTN t = 0;
	for (i = 0; i + 7 < n && v < 2; i++) if (p[i] == 6 && p[i + 1] == 3 && p[i + 2] == 0x55 && p[i + 3] == 4 && p[i + 4] == 3 && p[i + 6] < 0x80 && i + 7 + p[i + 6] <= n) { a = p + i + 7; t = p[i + 6]; v++; }
	while (a && k < m && (UINTN)k < t) { o[k] = a[k] >= 32 && a[k] < 127 ? a[k] : '?'; k++; }
	o[k] = 0;
}
static int signatures(const UINT8 *p, UINTN n)
{
	UINTN o = 0; int q = 0;
	while (o < n && q < LM) {
		UINT32 a = u32(p + o + 16), c = u32(p + o + 20), e = u32(p + o + 24); CHAR16 l[72], *w; const UINT8 *g = p + o + 28 + c; int x = same(p + o, &g_x509, 16), i;
		w = num(l, q + 1, 2); w = put(w, x ? L"|X.509  |" : same(p + o, &g_s256, 16) ? L"|SHA256 |" : L"|Other  |", 0); w = num(w, (a - 28 - c) / e, 4); w = put(w, L"|", 0); w = num(w, a, 5); w = put(w, L"|", 0);
		for (i = 3; i >= 0; i--) { *w++ = L"0123456789ABCDEF"[g[i] >> 4]; *w++ = L"0123456789ABCDEF"[g[i] & 15]; }
		w = put(w, L"|", 0); if (x) subject(g + 16, e - 16, w, 32); else *w = 0;
		set_text(list0 + q++, l); o += a;
	}
	return q;
}
static EFI_STATUS details(int k) { UINT8 *p; UINTN n; EFI_STATUS r = copy_key(k, &p, &n); if (r) return r; show_list(L"List|Sig.Type|Count| Size|Owner GUID|Certificate Data", signatures(p + 40, n)); free_mem(p); return CANCELLED; }
static EFI_STATUS remove_sig(int k, int (*want)(const UINT8 *, int, int), int target)
{
	UINT8 *p; UINTN n, o = 0, d = 0, i; int q = 0, t = 0; EFI_STATUS r = copy_key(k, &p, &n); if (r) return r;
	while (o < n) { UINT32 a = u32(p + 40 + o + 16); if (want(p + 40 + o, q++, target)) t++; else { for (i = 0; i < a; i++) ((volatile UINT8 *)p)[40 + d + i] = p[40 + o + i]; d += a; } o += a; }
	r = !t ? NOT_FOUND : !d ? erase_key(k) : swap(k, p, d + 40); free_mem(p); dbg("MENU remove "); dbg_hex(k); dbg_hex(t); dbg_hex(d); dbg_hex(r); dbg("\n"); return r;
}
static int by_index(const UINT8 *p, int q, int target) { (void)p; return q == target; }
static int by_ca(const UINT8 *p, int q, int target)
{
	static const char *const n[] = { "Microsoft Corporation UEFI CA 2011", "Microsoft UEFI CA 2023", "Microsoft Option ROM UEFI CA 2023" }; CHAR16 c[40]; UINT32 h = u32(p + 20); int i, j; (void)q; (void)target;
	if (!same(p, &g_x509, 16)) return 0;
	subject(p + 28 + h + 16, u32(p + 24) - 16, c, 39);
	for (i = 0; i < 3; i++) { for (j = 0; n[i][j] && c[j] == n[i][j]; j++) { } if (!n[i][j] && !c[j]) return 1; }
	return 0;
}
static EFI_STATUS delete_key(int k)
{
	UINT8 *p; UINTN n; int s; EFI_STATUS r;
	if (k == 5) { if (box(L"Delete", L"WARNING: Removing 'PK' will reset the System to Setup/Audit Mode", 3)) return CANCELLED; return erase_key(k); }
	if (!box(L"Delete Security Key/Database", L"Press 'Yes' to delete the variable, or 'No'\r\n to delete only a certificate from the key database", 3)) { join_text(phrase, "Confirm deletion of '", keys[k].n, "' variable from NVRAM", 0, "", 1400); return box(L"Delete", phrase, 3) ? CANCELLED : erase_key(k); }
	r = copy_key(k, &p, &n); if (r) return r;
	s = show_list(L"List|Sig.Type|Count| Size|Owner GUID|Certificate Data", signatures(p + 40, n)); free_mem(p); if (s < 0) return CANCELLED;
	join_text(phrase, "Confirm certificate removal from '", keys[k].n, "' database", 0, "", 1400); return box(L"Delete", phrase, 3) ? CANCELLED : remove_sig(k, by_index, s);
}
static EFI_STATUS export_keys(int sel)
{
	VOID **fs, **root, **f; UINT8 *p; UINTN n, t; int k, q = 0; CHAR16 l[48], *w; EFI_STATUS r = pick_disk(&fs); if (r) return r;
	r = ((EFI_STATUS (EFIAPI *)(VOID *, VOID **))fs[1])(fs, (VOID **)&root); if (r) return r;
	for (k = 0; k < NC && !r; k++) {
		if ((sel >= 0 && k != sel) || !size(k)) continue;
		r = copy_key(k, &p, &n); if (r) break;
		if (!((OPEN_FN)root[1])(root, (VOID **)&f, keys[k].n, 3, 0)) { r = ((CLOSE_FN)f[3])(f); if (r) { free_mem(p); break; } }
		r = ((OPEN_FN)root[1])(root, (VOID **)&f, keys[k].n, 0x8000000000000003ULL, 0);
		if (!r) { t = n; r = ((READ_FN)f[5])(f, &t, p + 40); if (!r && t != n) r = 0x8000000000000007ULL; { EFI_STATUS c = ((CLOSE_FN)f[2])(f); if (!r) r = c; } if (!r) q++; }
		free_mem(p);
	}
	((CLOSE_FN)root[2])(root); dbg("MENU export "); dbg_hex(q); dbg_hex(r); dbg("\n");
	if (r) { box(L"Failed", L"Error While Writing to a File", 1); return CANCELLED; }
	w = num(l, q, 1); w = put(w, L" variable(s) saved to disk", 0); *w = 0; box(L"Save Security Key/Database", l, 1); return CANCELLED;
}
static EFI_STATUS key_row(int k)
{
	static const CHAR16 *const t[] = { L"Details", L"Export", L"Update", L"Append", L"Delete" }; int s, i, q = 0, m[5]; UINTN z = size(k);
	for (i = 0; i < 5; i++) if ((z || i == 2 || i == 3) && !(k == 5 && i == 3)) { set_text(list0 + q, t[i]); m[q++] = i; }
	s = show_list(keys[k].t, q); if (s < 0) return CANCELLED;
	s = m[s]; return s == 0 ? details(k) : s == 1 ? export_keys(k) : s == 4 ? delete_key(k) : enroll(k, s == 3);
}
#ifdef TEST_BUILD
static UINT8 cmos_read(UINT8 i) { return i < 0xec ? 0xff : ((volatile UINT8 *)0x10020000)[i - 0xec]; }
static VOID cmos_write(UINT8 i, UINT8 v) { if (i >= 0xec) ((volatile UINT8 *)0x10020000)[i - 0xec] = v; }
#else
static UINT8 cmos_read(UINT8 i) { UINT8 v; __asm__ volatile("outb %b0, %w1" :: "a"(i), "d"(0x72)); __asm__ volatile("inb %w1, %b0" : "=a"(v) : "d"(0x73)); return v; }
static VOID cmos_write(UINT8 i, UINT8 v) { __asm__ volatile("outb %b0, %w1" :: "a"(i), "d"(0x72)); __asm__ volatile("outb %b0, %w1" :: "a"(v), "d"(0x73)); }
#endif
static VOID reset_counter(UINT8 i, UINT8 a, UINT8 b, UINT8 m) { UINT8 n = cmos_read(i + 2); if (cmos_read(i) != a || cmos_read(i + 1) != b || cmos_read(i + 3) != (UINT8)~n || (n & 0x7f) > 6 || (n & m) != m || n == m) return; cmos_write(i + 2, m); cmos_write(i + 3, (UINT8)~m); }
static VOID reset_counters(VOID) { reset_counter(0xec, 'S', 'B', 0x80); reset_counter(0xe8, 'T', 'C', 0); }
static EFI_STATUS EFIAPI callback(VOID *t, UINTN a, UINT16 q, UINT8 tp, UINT8 *v, UINTN *r)
{
	EFI_STATUS e = 0; UINT8 one = 1; (void)t; if (r) *r = 0;
	if (a == 3) { refresh_table(); return 0; }
	if (a != (tp == 0xc ? 0 : 1)) return 0x8000000000000003ULL;
	reset_counters();
	dbg("MENU call "); dbg_hex(q); if (v) dbg_hex(*v); dbg("\n");
	if (q == 0x2763) { if (v && *v && byte(L"SetupMode")) box(L"Platform in Setup Mode!", L"Secure Boot can be enabled when Platform is in User Mode. Repeat operation after enrolling Platform Key(PK)", 1); return 0; }
	if (q == 0x2765 || q == 0x276c) { if (box(L"Reset To Setup Mode", L"Deleting all variables will reset the\r\nPlatform to Setup Mode\r\nDo you want to proceed?", 3)) return 0; e = all_keys(0); }
	else if (q == 0x2766 || q == 0x276d) { if (box(L"Install factory defaults", L"Press 'Yes' to proceed 'No' to cancel", 3)) return 0; e = all_keys(1); }
	else if (q == 0x2771) { if (box(L"Restore DB defaults", L"Press 'Yes' to proceed 'No' to cancel", 3)) return 0; e = load_factory(3); }
	else if (q == 0x2767) { if (!byte(L"SetupMode") && box(L"Enter Audit Mode", L"WARNING: Removing 'PK' will reset the System to Setup/Audit Mode", 3)) return 0; e = SET(L"AuditMode", &g_efi, 6, 1, &one); }
	else if (q == 0x2768) e = SET(L"DeployedMode", &g_efi, 6, 1, &one);
	else if (q == 0x276e) e = export_keys(-1);
	else if (q == 0x276f) e = enroll_image();
	else if (q == 0x2770) { if (box(L"Remove 'UEFI CA' from DB", L"Press 'Yes' to proceed 'No' to cancel", 3)) return 0; e = remove_sig(3, by_ca, 0); }
	else if (q >= 0x2772 && q <= 0x2777) { static const UINT8 order[NC] = { 5, 4, 3, 0, 1, 2 }; e = key_row(order[q - 0x2772]); }
	else return 0;
	dbg("MENU result "); dbg_hex(e); dbg("\n"); refresh_table();
	if (e == CANCELLED) return 0;
	if ((q == 0x276f || q == 0x2770 || q >= 0x2772) && e == UNSUPPORTED) { box(L"Failed", L"This file is not valid for this operation", 1); return 0; }
	if (q == 0x276f || q == 0x2770 || q >= 0x2772) { box(e ? L"Failed" : L"Success", e ? L"The keys were not changed.\r\nSet Secure Boot Mode to Custom, save, restart and try again" : L"The keys were changed", 1); return 0; }
	if (e) box(L"Failed", L"Secure Variable Update is locked down\r\nTry again after System reboot", 1);
	return 0;
}
static VOID *access[] = { extract, route, callback };
EFI_STATUS EFIAPI efi_main(EFI_HANDLE self, EFI_SYSTEM_TABLE *st)
{
	typedef EFI_STATUS (EFIAPI *IP)(EFI_HANDLE *, const EFI_GUID *, UINT32, VOID *); typedef EFI_STATUS (EFIAPI *LP)(const EFI_GUID *, VOID *, VOID **);
	typedef EFI_STATUS (EFIAPI *NP)(VOID *, VOID *, EFI_HANDLE, VOID **); VOID **db; EFI_HANDLE h = 0; EFI_STATUS r;
	(void)self; S = st; BS = st->BootServices;
	r = ((LP)BS->LocateProtocol)(&g_db, 0, (VOID **)&db); if (r) return r;
	r = ((IP)BS->InstallProtocolInterface)(&h, &g_dp, 0, path); if (r) return r;
	r = ((IP)BS->InstallProtocolInterface)(&h, &g_ca, 0, access); if (r) return r;
	r = ((NP)db[0])(db, packages, h, &hii); dbg("MENU ready "); dbg_hex(r); dbg("\n"); if (!r) refresh_table(); return r;
}
