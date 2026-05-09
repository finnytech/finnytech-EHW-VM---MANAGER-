#include "ehw_core_matrix.hpp"
#include "hardware_bus.hpp"
#include "psu.hpp"
#include "clock_gen.hpp"
#include "tpu_cluster.hpp"
#include "lpu_node.hpp"
#include "mmu_vram.hpp"
#include "nvme_storage.hpp"
#include "vmm_manager.hpp"
#include "apic_controller.hpp"
#include "pcie_root.hpp"
#include "vga_device.hpp"
#include "usb_xhci.hpp"
#include "virtio_net.hpp"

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

static EHW_PCIe_Root global_pcie_root;
static EHW_VGA_Adapter global_vga_adapter;
static EHW_USB_Controller global_usb_controller;
static EHW_VirtioNet global_virtio_net;

extern "C" EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable) {
    (void)ImageHandle; // Unused

    EHW_CoreMatrix::global_instance = &global_core_matrix;
    EHW_TPUCluster::global_instance = &global_tpu_cluster;
    EHW_LPUNode::global_instance = &global_lpu_node;
    EHW_MMU::global_instance = &global_mmu;
    EHW_NVMeController::global_instance = &global_nvme_controller;
    EHW_PCIe_Root::global_instance = &global_pcie_root;
    EHW_VGA_Adapter::global_instance = &global_vga_adapter;
    EHW_USB_Controller::global_instance = &global_usb_controller;
    EHW_VirtioNet::global_instance = &global_virtio_net;

    MainboardBus bus;
    PSU psu(&bus);
    ClockGenerator clock(&bus);
    EHW_IOAPIC ioapic(&bus);

    global_usb_controller.connect_bus(&bus);
    global_virtio_net.connect_bus(&bus);

    bus.subscribe(EHW_CoreMatrix::handle_signal);
    bus.subscribe(EHW_TPUCluster::handle_signal);
    bus.subscribe(EHW_LPUNode::handle_signal);
    bus.subscribe(EHW_MMU::handle_signal);
    bus.subscribe(EHW_NVMeController::handle_signal);
    bus.subscribe(EHW_VGA_Adapter::handle_signal);
    bus.subscribe(EHW_VirtioNet::handle_signal);

    EHW_VirtualMachine vmm;
    vmm.allocated_cores = 60000;
    vmm.allocated_ram_mb = 20 * 1024 * 1024; // 20TB in MB

    // Manual string copy since we don't have standard library strcpy
    const char* bios = "OVMF.fd";
    for (int i = 0; i < 8; ++i) {
        vmm.bios_path[i] = bios[i];
    }

    vmm.load_bios_into_mmu(vmm.bios_path);

    for (int i = 0; i < 60000; ++i) {
        global_core_matrix.instruction_pointer[i] = 0xFFFFFFF0;
        // Start halted, core 0 will wake up others or a broadcast will wake them up
    }

    SystemTable->ConOut->OutputString(SystemTable->ConOut, u"[+] EHW ENTERPRISE VMM: Virtio-Net Gigabit Controller Online. Uplink established...\r\n");

    psu.turn_on();

    // Simulate initial wake up broadcast (INIT IPI) to start fetching BIOS instructions
    ioapic.route_irq(1, 0xFFFFFFFF);

    while (1) {
        clock.tick();
    }

    return 0;
}
