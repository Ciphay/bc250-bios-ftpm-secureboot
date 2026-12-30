#include "../efi/efi.h"
typedef struct SEC SEC;
typedef EFI_STATUS (EFIAPI *AUTHENTICATE)(const SEC *, const UINT8 *, VOID *, UINTN, BOOLEAN);
struct SEC { AUTHENTICATE authenticate; };
typedef struct { EFI_STATUS (EFIAPI *measure)(BOOLEAN, VOID *, UINTN, UINT64, UINT16, EFI_HANDLE, const UINT8 *); } MEASURE;
static const EFI_GUID sec_guid = { 0x94ab2f58, 0x1438, 0x4ef1, { 0x91, 0x52, 0x18, 0x94, 0x1a, 0x3a, 0x0e, 0x68 } };
static const EFI_GUID measure_guid = { 0x8c4c9a41, 0xbf56, 0x4627, { 0x9e, 0x0a, 0xc8, 0x38, 0x6d, 0x66, 0x11, 0x5c } };
static AUTHENTICATE original;
static MEASURE *tcg2;

static VOID record(const UINT8 *path, UINT8 *b, UINTN n)
{
	const UINT8 *p;
	UINT32 k;
	UINT16 kind;
	if (!path || !b || n < 0x100 || b[0] != 'M' || b[1] != 'Z') return;
	k = *(UINT32 *)(b + 60);
	if (k > n - 0x80 || *(UINT32 *)(b + k) != 0x4550) return;
	kind = *(UINT16 *)(b + k + 0x5c);
	if (kind < 10 || kind > 12) return;
	for (p = path; p[0] != 0x7f; p += p[2] | p[3] << 8) if ((p[2] | p[3] << 8) < 4 || (p[0] == 4 && (p[1] == 6 || p[1] == 7))) return;
	tcg2->measure(0, b, n, *(UINT16 *)(b + k + 24) == 0x20b ? *(UINT64 *)(b + k + 48) : *(UINT32 *)(b + k + 52), kind, 0, path);
}
static EFI_STATUS EFIAPI authenticate(const SEC *self, const UINT8 *path, VOID *b, UINTN n, BOOLEAN policy)
{
	EFI_STATUS r = original(self, path, b, n, policy);
	if (!r) record(path, b, n);
	return r;
}
EFI_STATUS EFIAPI efi_main(EFI_HANDLE self, EFI_SYSTEM_TABLE *st)
{
	SEC *s = 0;
	EFI_STATUS r;
	(void)self;
	r = st->BootServices->LocateProtocol(&sec_guid, 0, (VOID **)&s);
	if (!r) r = st->BootServices->LocateProtocol(&measure_guid, 0, (VOID **)&tcg2);
	if (r) return r;
	original = s->authenticate;
	s->authenticate = authenticate;
	return 0;
}
