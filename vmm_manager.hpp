#pragma once
#include "mmu_vram.hpp"

struct EHW_VirtualMachine {
    uint32_t allocated_cores;
    uint64_t allocated_ram_mb;
    char bios_path[256];
    char iso_path[256];

    void load_bios_into_mmu(const char* filepath) {
        // Stub: simulate loading BIOS into MMU at the x86 Reset Vector address
        uint64_t reset_vector = 0xFFFFFFF0;

        // Use the global instance to emit a memory write to simulate mapping the BIOS
        if (EHW_MMU::global_instance) {
            EHW_MMU::global_instance->handle_memory_io(reset_vector, 1);
        }

        // Prevent optimization removal of the filepath parsing stub
        volatile const char* dummy = filepath;
        (void)dummy;

        asm volatile("" : : : "memory");
    }
};
