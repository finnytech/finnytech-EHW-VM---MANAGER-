#pragma once
#include "mmu_vram.hpp"
#include "acpi_generator.hpp"

struct EHW_VirtualMachine {
    uint32_t allocated_cores;
    uint64_t allocated_ram_mb;
    char bios_path[256];
    char iso_path[256];

    void load_bios_into_mmu(const char* filepath) {
        if (EHW_MMU::global_instance) {
            // Generate ACPI Hyper-Matrix Tables before loading the BIOS
            uint64_t acpi_base = 0x000E0000;
            EHW_ACPI_Tables::generate_madt(EHW_MMU::global_instance, acpi_base);
            // 480044 bytes for MADT, we put SRAT at 0x000E0000 + 480100 to ensure we are inside the 512KB acpi_ram buffer
            EHW_ACPI_Tables::generate_srat(EHW_MMU::global_instance, acpi_base + 480100);

            // Stub for EFI Simple File System Protocol mapping
            // In reality, this would open the file via UEFI Boot Services.
            // For now, we inject some dummy opcodes simulating the first bytes of the BIOS
            uint8_t dummy_payload[] = { 0x90, 0xB8, 0xEF, 0xBE, 0xAD, 0xDE, 0xF4 }; // NOP, MOV eax, DEADBEEF, HLT
            EHW_MMU::global_instance->load_binary_payload(dummy_payload, sizeof(dummy_payload));

            // Emit a memory write signal to notify the bus that mapping occurred
            uint64_t reset_vector = 0xFFFFFFF0;
            EHW_MMU::global_instance->handle_memory_io(reset_vector, 1);
        }

        volatile const char* dummy = filepath;
        (void)dummy;
        asm volatile("" : : : "memory");
    }
};
