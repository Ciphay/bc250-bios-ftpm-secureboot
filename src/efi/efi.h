#ifndef BC250_EFI_H
#define BC250_EFI_H
#define EFIAPI __attribute__((ms_abi))
#define VOID void
typedef unsigned char UINT8, BOOLEAN;
typedef unsigned short UINT16, CHAR16;
typedef unsigned int UINT32;
typedef unsigned long long UINT64, UINTN, EFI_STATUS, EFI_PHYSICAL_ADDRESS;
typedef long long INT64;
typedef void *EFI_HANDLE, *EFI_EVENT;
typedef struct { UINT32 a; UINT16 b, c; UINT8 d[8]; } EFI_GUID;
#define EFI_ERROR(r) ((r) >> 63)
#define EFI_UNSUPPORTED 0x8000000000000003ull
#define EFI_NOT_FOUND 0x800000000000000eull
#define EVT_NOTIFY_SIGNAL 0x200
enum { AllocateMaxAddress = 1 };
enum { EfiReservedMemoryType = 0 };
typedef VOID (EFIAPI *EFI_EVENT_NOTIFY)(EFI_EVENT, VOID *);
typedef EFI_STATUS (EFIAPI *EFI_ALLOCATE_PAGES)(UINT32, UINT32, UINTN, EFI_PHYSICAL_ADDRESS *);
typedef EFI_STATUS (EFIAPI *EFI_FREE_PAGES)(EFI_PHYSICAL_ADDRESS, UINTN);
typedef struct { EFI_GUID VendorGuid; VOID *VendorTable; } EFI_CONFIGURATION_TABLE;
typedef struct {
	UINT64 header[3];
	VOID *GetTime;
	VOID *SetTime;
	VOID *GetWakeupTime;
	VOID *SetWakeupTime;
	VOID *SetVirtualAddressMap;
	VOID *ConvertPointer;
	EFI_STATUS (EFIAPI *GetVariable)(CHAR16 *, EFI_GUID *, UINT32 *, UINTN *, VOID *);
	VOID *GetNextVariableName;
	VOID *SetVariable;
	VOID *GetNextHighMonotonicCount;
	VOID *ResetSystem;
	VOID *UpdateCapsule;
	VOID *QueryCapsuleCapabilities;
	VOID *QueryVariableInfo;
} EFI_RUNTIME_SERVICES;
typedef struct {
	UINT64 header[3];
	VOID *RaiseTPL;
	VOID *RestoreTPL;
	VOID *AllocatePages;
	VOID *FreePages;
	VOID *GetMemoryMap;
	EFI_STATUS (EFIAPI *AllocatePool)(UINT32, UINTN, VOID **);
	EFI_STATUS (EFIAPI *FreePool)(VOID *);
	VOID *CreateEvent;
	VOID *SetTimer;
	VOID *WaitForEvent;
	VOID *SignalEvent;
	VOID *CloseEvent;
	VOID *CheckEvent;
	VOID *InstallProtocolInterface;
	VOID *ReinstallProtocolInterface;
	VOID *UninstallProtocolInterface;
	VOID *HandleProtocol;
	VOID *Reserved;
	VOID *RegisterProtocolNotify;
	VOID *LocateHandle;
	VOID *LocateDevicePath;
	VOID *InstallConfigurationTable;
	VOID *LoadImage;
	VOID *StartImage;
	VOID *Exit;
	VOID *UnloadImage;
	VOID *ExitBootServices;
	VOID *GetNextMonotonicCount;
	EFI_STATUS (EFIAPI *Stall)(UINTN);
	VOID *SetWatchdogTimer;
	VOID *ConnectController;
	VOID *DisconnectController;
	VOID *OpenProtocol;
	VOID *CloseProtocol;
	VOID *OpenProtocolInformation;
	VOID *ProtocolsPerHandle;
	VOID *LocateHandleBuffer;
	EFI_STATUS (EFIAPI *LocateProtocol)(const EFI_GUID *, VOID *, VOID **);
	VOID *InstallMultipleProtocolInterfaces;
	VOID *UninstallMultipleProtocolInterfaces;
	VOID *CalculateCrc32;
	VOID *CopyMem;
	VOID *SetMem;
	VOID *CreateEventEx;
} EFI_BOOT_SERVICES;
typedef struct {
	UINT64 header[3];
	CHAR16 *FirmwareVendor;
	UINT32 FirmwareRevision;
	VOID *ConsoleInHandle;
	VOID *ConIn;
	VOID *ConsoleOutHandle;
	VOID *ConOut;
	VOID *StandardErrorHandle;
	VOID *StdErr;
	EFI_RUNTIME_SERVICES *RuntimeServices;
	EFI_BOOT_SERVICES *BootServices;
	UINTN NumberOfTableEntries;
	EFI_CONFIGURATION_TABLE *ConfigurationTable;
} EFI_SYSTEM_TABLE;
#define EFI_ACPI_TABLE_PROTOCOL_GUID { 0xffe06bdd, 0x6107, 0x46a6, { 0x7b, 0xb2, 0x5a, 0x9c, 0x7e, 0xc5, 0x27, 0x5c } }
typedef struct EFI_ACPI_TABLE_PROTOCOL {
	EFI_STATUS (EFIAPI *InstallAcpiTable)(struct EFI_ACPI_TABLE_PROTOCOL *, VOID *, UINTN, UINTN *);
	EFI_STATUS (EFIAPI *UninstallAcpiTable)(struct EFI_ACPI_TABLE_PROTOCOL *, UINTN);
} EFI_ACPI_TABLE_PROTOCOL;
#endif
