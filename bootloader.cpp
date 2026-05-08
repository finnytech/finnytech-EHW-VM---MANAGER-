#include "ehw_core_matrix.hpp"
#include "hardware_bus.hpp"
#include "psu.hpp"
#include "clock_gen.hpp"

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
EHW_CoreMatrix* EHW_CoreMatrix::global_instance = nullptr;

extern "C" EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable) {
    (void)ImageHandle; // Unused

    EHW_CoreMatrix::global_instance = &global_core_matrix;

    MainboardBus bus;
    PSU psu(&bus);
    ClockGenerator clock(&bus);

    bus.subscribe(EHW_CoreMatrix::handle_signal);

    SystemTable->ConOut->OutputString(SystemTable->ConOut, u"[+] EHW GOD-TIER HYPERVISOR: 60,000 Cores in BSS. Initiating Sync...\r\n");

    psu.turn_on();

    while (1) {
        clock.tick();
    }

    return 0;
}
