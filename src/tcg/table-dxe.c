#include "../efi/efi.h"
#include "../efi/ssdt.h"
typedef EFI_STATUS (EFIAPI *CREATE_FN)(UINT32, UINTN, EFI_EVENT_NOTIFY, VOID *, const EFI_GUID *, EFI_EVENT *);
typedef UINT32 U32 __attribute__((aligned(1)));
typedef UINT64 U64 __attribute__((aligned(1)));
typedef struct { BOOLEAN (EFIAPI *base)(UINT64 *); } PSP;
typedef struct TPM { EFI_STATUS (EFIAPI *capability)(struct TPM *, VOID *); VOID *others[2]; EFI_STATUS (EFIAPI *send)(struct TPM *, UINT32, const UINT8 *, UINT32, UINT8 *); } TPM;
static const EFI_GUID psp_guid = { 0xa0bc6e92, 0xdb71, 0x4eb9, { 0x87, 0x88, 0x1a, 0x36, 0xe2, 0x70, 0x51, 0x63 } };
static const EFI_GUID tpm_guid = { 0x607f766c, 0x7455, 0x42be, { 0x93, 0x0b, 0xe4, 0xd7, 0x6d, 0xb2, 0x72, 0x0f } };
static const EFI_GUID acpi_guid = EFI_ACPI_TABLE_PROTOCOL_GUID;
static const EFI_GUID ready_guid = { 0x7ce88fb3, 0x4bd7, 0x4679, { 0x87, 0xa8, 0xa8, 0xd8, 0xde, 0xe5, 0x0d, 0x2b } };
static UINT32 tpm2[13] = { 0x324d5054, 52, 0x43420003, 0x20303532, 0x35324342, 0x50535030, 1, 0x54464342, 1, 0, 0, 0, 2 };
static EFI_BOOT_SERVICES *bs;
static BOOLEAN done;

static VOID EFIAPI publish(EFI_EVENT e, VOID *x)
{
	static const UINT8 request[12] = { 0x80, 1, 0, 0, 0, 12, 0, 0, 1, 0x7b, 0, 8 };
	static UINT8 reply[64];
	EFI_ACPI_TABLE_PROTOCOL *acpi;
	UINT64 regs = 0, cap[5];
	UINTN i, k, n;
	TPM *tpm;
	PSP *psp;
	(void)e; (void)x;
	if (done) return;
	done = 1;
	for (i = 0; i < 5; i++) ((volatile UINT64 *)cap)[i] = 0;
	*(UINT8 *)cap = 36;
	if (bs->LocateProtocol(&tpm_guid, 0, (VOID **)&tpm) || tpm->capability(tpm, cap) || !((UINT8 *)cap)[16]) return;
	if (tpm->send(tpm, sizeof(request), request, sizeof(reply), reply) || reply[0] != 0x80 || reply[5] != 20 || reply[6] || reply[7] || reply[8] || reply[9]) return;
	if (bs->LocateProtocol(&psp_guid, 0, (VOID **)&psp) || !psp->base(&regs) || regs >> 32 || (regs & 0xfffff) != 0x10500) return;
	if (bs->LocateProtocol(&acpi_guid, 0, (VOID **)&acpi)) return;
	*(U64 *)&tpm2[10] = regs + 0x10;
	*(U32 *)(ssdt + SSDT_BASE) = (UINT32)regs;
	*(U32 *)(ssdt + SSDT_START) = (UINT32)regs + 0x1c;
	if (acpi->InstallAcpiTable(acpi, ssdt, sizeof(ssdt), &k)) return;
	if (acpi->InstallAcpiTable(acpi, tpm2, sizeof(tpm2), &n)) acpi->UninstallAcpiTable(acpi, k);
}
EFI_STATUS EFIAPI efi_main(EFI_HANDLE self, EFI_SYSTEM_TABLE *st)
{
	EFI_EVENT e;
	(void)self;
	bs = st->BootServices;
	return ((CREATE_FN)bs->CreateEventEx)(EVT_NOTIFY_SIGNAL, 16, publish, 0, &ready_guid, &e);
}
