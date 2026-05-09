#pragma once
#include "hardware_bus.hpp"

typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;

struct EHW_VGA_Adapter {
    // 800x600 resolution, 32 bits per pixel (4 bytes) = 1,920,000 bytes.
    // Allocated linearly for maximum Cache-Locality.
    uint32_t framebuffer[800 * 600];

    // The BAR0 address we exposed in the PCIe Config Space
    const uint64_t framebuffer_base_address = 0xFD000000;

    static EHW_VGA_Adapter* global_instance;

    EHW_VGA_Adapter() {
        // Initialize to black
        for (int i = 0; i < (800 * 600); ++i) {
            framebuffer[i] = 0xFF000000; // Alpha 255, R=0, G=0, B=0
        }
    }

    static void handle_signal(const HardwareSignal& sig) {
        if (global_instance) {
            // A memory write to the VRAM range
            if (sig.pin_id == PIN_MEM_WRITE && sig.state == 1) {
                uint64_t phys_addr = sig.target_id; // Using target_id as simulated address

                if (phys_addr >= global_instance->framebuffer_base_address &&
                    phys_addr < (global_instance->framebuffer_base_address + (800 * 600 * 4))) {

                    uint64_t offset = phys_addr - global_instance->framebuffer_base_address;
                    uint32_t pixel_index = offset / 4; // 4 bytes per pixel

                    // The payload holds the simulated pixel color data
                    global_instance->framebuffer[pixel_index] = sig.payload;

                    asm volatile("" : : : "memory");
                }
            }
        }
    }
};

EHW_VGA_Adapter* EHW_VGA_Adapter::global_instance = nullptr;
