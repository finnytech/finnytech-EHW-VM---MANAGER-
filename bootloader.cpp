#include "ehw_core_matrix.hpp"

typedef char16_t CHAR16;
typedef unsigned long long EFI_STATUS;
typedef void* EFI_HANDLE;

extern "C" {
    int _fltused = 0;
}

struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    void* Dummy; // Padding for Reset function pointer
    EFI_STATUS (*OutputString)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, const CHAR16* String);
};

struct EFI_SYSTEM_TABLE {
    char Dummy[64]; // Padding for preceding fields to reach ConOut
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* ConOut;
};

static EHW_CoreMatrix global_core_matrix;

extern "C" EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable) {
    (void)ImageHandle; // Unused

    SystemTable->ConOut->OutputString(SystemTable->ConOut, u"[+] EHW GOD-TIER HYPERVISOR: 60,000 Cores in BSS. Initiating Sync...\r\n");

    while (1) {
        global_core_matrix.batch_tick_cores(10000);
    }

    return 0;
}
