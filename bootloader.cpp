#include "ehw_core_matrix.hpp"

// Minimal UEFI Definitions
typedef char16_t CHAR16;
typedef unsigned long long EFI_STATUS;
typedef void* EFI_HANDLE;

#define EFI_SUCCESS 0

struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    void* Reset;
    EFI_STATUS (*OutputString)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL*, const CHAR16*);
    // Pad to match exact offsets if needed, but OutputString is second element (offset 8 on x64)
};

struct EFI_SYSTEM_TABLE {
    char Header[24];
    CHAR16* FirmwareVendor;
    uint32_t FirmwareRevision;
    uint32_t _pad;
    EFI_HANDLE ConsoleInHandle;
    void* ConIn;
    EFI_HANDLE ConsoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* ConOut;
};

// Required for some Windows target compiler setups
extern "C" { int _fltused = 0; }

static EHW_CoreMatrix global_core_matrix;

extern "C" EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable) {
    (void)ImageHandle; // Unused

    // Clear screen or direct output
    SystemTable->ConOut->OutputString(SystemTable->ConOut, u"[+] EHW GOD-TIER HYPERVISOR: 60,000 Cores in BSS. Initiating Sync...\r\n");

    while(1) {
        global_core_matrix.batch_tick_cores(10000);
    }

    return EFI_SUCCESS;
}
