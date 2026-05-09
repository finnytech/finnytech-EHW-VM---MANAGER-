#pragma once
#include "hardware_bus.hpp"

// Forward declaration of basic types since we can't use standard libraries
typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;

struct EHW_MMU {
    void* page_directory_l1[512]; // Sparse pointer array for 1st level page tables
    uint8_t simulated_rom[1024];  // Small buffer to simulate mapped BIOS payload
    uint8_t acpi_ram[1024 * 512]; // 512KB reserved for ACPI tables at 0x000E0000

    static EHW_MMU* global_instance;

    EHW_MMU() {
        for (int i = 0; i < 512; ++i) {
            page_directory_l1[i] = nullptr;
        }
        for (int i = 0; i < 1024; ++i) {
            simulated_rom[i] = 0x90; // Default to NOP
        }
        for (int i = 0; i < (1024 * 512); ++i) {
            acpi_ram[i] = 0x00;
        }
    }

    void load_binary_payload(const uint8_t* payload, uint32_t length) {
        // Simulates mapping an EFI file into the VRAM at the reset vector location
        uint32_t copy_len = (length < 1024) ? length : 1024;
        for (uint32_t i = 0; i < copy_len; ++i) {
            simulated_rom[i] = payload[i];
        }
    }

    void write_acpi_byte(uint64_t address, uint8_t value) {
        if (address >= 0x000E0000 && address < 0x000E0000 + (1024 * 512)) {
            acpi_ram[address - 0x000E0000] = value;
        }
    }

    uint8_t fetch_byte(uint64_t address) {
        // If the address is within our simulated reset vector range
        if (address >= 0xFFFFFFF0 && address < 0xFFFFFFF0 + 1024) {
            return simulated_rom[address - 0xFFFFFFF0];
        }
        // If it's in the ACPI range
        if (address >= 0x000E0000 && address < 0x000E0000 + (1024 * 512)) {
            return acpi_ram[address - 0x000E0000];
        }
        return 0x90; // Fallback NOP
    }

    static void handle_signal(const HardwareSignal& sig) {
        if ((sig.pin_id == PIN_MEM_READ || sig.pin_id == PIN_MEM_WRITE) && sig.state == 1) {
            if (global_instance) {
                // The source_id or another signal field could be used to pass the address.
                // For simulation purposes, we use a mock address here.
                uint64_t simulated_address = sig.source_id;
                uint8_t is_write = (sig.pin_id == PIN_MEM_WRITE) ? 1 : 0;
                global_instance->handle_memory_io(simulated_address, is_write);
            }
        }
    }

    void handle_memory_io(uint64_t address, uint8_t is_write) {
        // Prevent dead code elimination of the simulation logic
        volatile uint64_t dummy = address;
        volatile uint8_t write_flag = is_write;
        (void)dummy;
        (void)write_flag;

        // In a real sparse system, this would resolve the L1 pointer.
        // We ensure O(1) performance and avoid allocations for the fake hardware setup.
        asm volatile("" : : : "memory");
    }
};
