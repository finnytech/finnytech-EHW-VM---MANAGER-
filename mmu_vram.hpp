#pragma once
#include "hardware_bus.hpp"

// Forward declaration of basic types since we can't use standard libraries
typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;

struct EHW_MMU {
    void* page_directory_l1[512]; // Sparse pointer array for 1st level page tables

    static EHW_MMU* global_instance;

    EHW_MMU() {
        for (int i = 0; i < 512; ++i) {
            page_directory_l1[i] = nullptr;
        }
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
