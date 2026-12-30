#include "efi.h"
#include "ssdt.h"

typedef struct {
	BOOLEAN (EFIAPI *base)(UINT64 *);
	VOID *others[2];
	EFI_STATUS (EFIAPI *status)(UINT32 *);
} PSP;
typedef EFI_STATUS (EFIAPI *SETVAR)(const CHAR16 *, const EFI_GUID *, UINT32, UINTN, VOID *);
typedef EFI_STATUS (EFIAPI *CREATE_FN)(UINT32, UINTN, EFI_EVENT_NOTIFY, VOID *, const EFI_GUID *, EFI_EVENT *);
typedef UINT32 U32 __attribute__((aligned(1)));
typedef UINT64 U64 __attribute__((aligned(1)));

enum { ERROR_REG = 0x14 / 4, START_REG = 0x1c / 4, CMD = 0x28 / 4, BUF_SIZE = 0x4000 };
enum { DISABLED = 1, LOCKED, NO_PSP, ABSENT, BUSY, NO_MEMORY, REGISTER_ERROR, NO_ANSWER, REFUSED, ALREADY_PRESENT, NO_ACPI, READY = 100 };

static const EFI_GUID psp_guid = { 0xa0bc6e92, 0xdb71, 0x4eb9, { 0x87, 0x88, 0x1a, 0x36, 0xe2, 0x70, 0x51, 0x63 } };
static const EFI_GUID acpi_guid = EFI_ACPI_TABLE_PROTOCOL_GUID;
static const EFI_GUID acpi20 = { 0x8868e871, 0xe4f1, 0x11d3, { 0xbc, 0x22, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81 } };
static const EFI_GUID ready_guid = { 0x7ce88fb3, 0x4bd7, 0x4679, { 0x87, 0xa8, 0xa8, 0xd8, 0xde, 0xe5, 0x0d, 0x2b } };
static const EFI_GUID g = { 0x5b2c0f7e, 0x3a41, 0x4c7e, { 0x9d, 0x15, 0xbc, 0x25, 0x0f, 0x79, 0x60, 0x01 } };
static const CHAR16 name[] = L"BC250FtpmState";
static EFI_SYSTEM_TABLE *st;
static UINT32 output[4];
static UINT32 tpm2[13] = { 0x324d5054, 52, 0x43420003, 0x20303532, 0x35324342, 0x50535030, 1, 0x54464342, 1, 0, 0, 0, 2 };

static UINT32 activate(VOID)
{
	EFI_BOOT_SERVICES *bs = st->BootServices;
	EFI_ACPI_TABLE_PROTOCOL *acpi;
	EFI_PHYSICAL_ADDRESS mem = 0xffffffff;
	volatile UINT32 *r, *c;
	volatile UINT8 *rsp;
	UINT32 new_regs[6], old_regs[6], i;
	UINT64 regs = 0;
	UINTN k, n;
	PSP *psp;

	for (n = 0; n < st->NumberOfTableEntries; n++) {
		const UINT64 *a = (const UINT64 *)&st->ConfigurationTable[n].VendorGuid, *b = (const UINT64 *)&acpi20;
		UINT8 *x;
		if (a[0] != b[0] || a[1] != b[1]) continue;
		x = (UINT8 *)*(U64 *)((UINT8 *)st->ConfigurationTable[n].VendorTable + 24);
		if (x) for (k = 36; k + 8 <= *(U32 *)(x + 4); k += 8)
			if (*(U64 *)(x + k) && *(U32 *)*(U64 *)(x + k) == tpm2[0]) return ALREADY_PRESENT;
	}
	if (EFI_ERROR(bs->LocateProtocol(&psp_guid, 0, (VOID **)&psp)) || EFI_ERROR(psp->status(&output[1])) || !psp->base(&regs) ||
	    regs >> 32 || (regs & 0xfffff) != 0x10500) return NO_PSP;
	if (output[1] != 1) return ABSENT;
	if (EFI_ERROR(bs->LocateProtocol(&acpi_guid, 0, (VOID **)&acpi))) return NO_ACPI;
	r = (volatile UINT32 *)regs;
	if (r[START_REG]) return BUSY;
	if (EFI_ERROR(((EFI_ALLOCATE_PAGES)bs->AllocatePages)(AllocateMaxAddress, EfiReservedMemoryType, 2 * BUF_SIZE / 4096, &mem))) return NO_MEMORY;
	c = (volatile UINT32 *)mem;
	for (i = 0; i < 2 * BUF_SIZE / 4; i++) c[i] = 0;
	new_regs[0] = new_regs[3] = BUF_SIZE;
	new_regs[1] = (UINT32)mem;
	new_regs[4] = (UINT32)mem + BUF_SIZE;
	new_regs[2] = new_regs[5] = 0;
	for (i = 0; i < 6; i++) { old_regs[i] = r[CMD + i]; r[CMD + i] = new_regs[i]; }
	for (i = 0; i < 6 && r[CMD + i] == new_regs[i]; i++);
	if (i < 6) {
		for (i = 0; i < 6; i++) r[CMD + i] = old_regs[i];
		((EFI_FREE_PAGES)bs->FreePages)(mem, 2 * BUF_SIZE / 4096);
		return REGISTER_ERROR;
	}
	c[0] = 0x00000180;
	c[1] = 0x00000c00;
	c[2] = 0x00004401;
	__asm__ volatile("mfence" ::: "memory");
	r[START_REG] = 1;
	for (i = 0; r[START_REG] && !r[ERROR_REG]; i++) {
		if (i == LIMIT * 1000) return NO_ANSWER;
		bs->Stall(1000);
	}
	__asm__ volatile("mfence" ::: "memory");
	r[CMD + 3] = BUF_SIZE;
	rsp = (volatile UINT8 *)mem + BUF_SIZE;
	output[2] = rsp[8] << 8 | rsp[9];
	if (r[ERROR_REG] || rsp[0] != 0x80 || rsp[1] != 1 || rsp[5] != 10 || rsp[6] || rsp[7] || (output[2] && output[2] != 0x100)) return REFUSED;
	*(U64 *)&tpm2[10] = regs + 0x10;
	*(U32 *)(ssdt + SSDT_BASE) = (UINT32)regs;
	*(U32 *)(ssdt + SSDT_START) = (UINT32)regs + 0x1c;
	if (EFI_ERROR(acpi->InstallAcpiTable(acpi, ssdt, sizeof(ssdt), &k))) return NO_ACPI;
	if (EFI_ERROR(acpi->InstallAcpiTable(acpi, tpm2, sizeof(tpm2), &n))) {
		acpi->UninstallAcpiTable(acpi, k);
		return NO_ACPI;
	}
	return READY;
}

static VOID EFIAPI before_boot(EFI_EVENT e, VOID *x)
{
	EFI_RUNTIME_SERVICES *rt = st->RuntimeServices;
	SETVAR write_var = (SETVAR)rt->SetVariable;
	UINT8 v = 0;
	UINTN n = 1;
	(void)e; (void)x;
	if (output[0]) return;
	output[0] = DISABLED;
	if (!EFI_ERROR(rt->GetVariable((CHAR16 *)name, (EFI_GUID *)&g, 0, &n, &v))) {
		if (v == 2) output[0] = LOCKED;
		if (v == 1) {
			v = 2;
			if (!EFI_ERROR(write_var(name, &g, 7, 1, &v))) output[0] = activate();
		}
	}
	write_var(name + 5, &g, 6, sizeof(output), output);
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE self, EFI_SYSTEM_TABLE *table)
{
	EFI_EVENT e;
	(void)self;
	st = table;
	return ((CREATE_FN)st->BootServices->CreateEventEx)(EVT_NOTIFY_SIGNAL, 8, before_boot, 0, &ready_guid, &e);
}
