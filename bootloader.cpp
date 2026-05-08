#include "ehw_core_matrix.hpp"
#include "hardware_bus.hpp"
#include "psu.hpp"
#include "clock_gen.hpp"
#include "tpu_cluster.hpp"
#include "lpu_node.hpp"
#include "mmu_vram.hpp"
#include "nvme_storage.hpp"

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

static EHW_TPUCluster global_tpu_cluster;
EHW_TPUCluster* EHW_TPUCluster::global_instance = nullptr;

static EHW_LPUNode global_lpu_node;
EHW_LPUNode* EHW_LPUNode::global_instance = nullptr;

static EHW_MMU global_mmu;
EHW_MMU* EHW_MMU::global_instance = nullptr;

static EHW_NVMeController global_nvme_controller;
EHW_NVMeController* EHW_NVMeController::global_instance = nullptr;

extern "C" EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable) {
    (void)ImageHandle; // Unused

    EHW_CoreMatrix::global_instance = &global_core_matrix;
    EHW_TPUCluster::global_instance = &global_tpu_cluster;
    EHW_LPUNode::global_instance = &global_lpu_node;
    EHW_MMU::global_instance = &global_mmu;
    EHW_NVMeController::global_instance = &global_nvme_controller;

    MainboardBus bus;
    PSU psu(&bus);
    ClockGenerator clock(&bus);

    bus.subscribe(EHW_CoreMatrix::handle_signal);
    bus.subscribe(EHW_TPUCluster::handle_signal);
    bus.subscribe(EHW_LPUNode::handle_signal);
    bus.subscribe(EHW_MMU::handle_signal);
    bus.subscribe(EHW_NVMeController::handle_signal);

    SystemTable->ConOut->OutputString(SystemTable->ConOut, u"[+] EHW HYPERVISOR: 60k Cores, TPUs/LPUs, 20TB VRAM, 50PB NVMe Online. ZYKLUS START...\r\n");

    psu.turn_on();

    while (1) {
        clock.tick();
    }

    return 0;
}
