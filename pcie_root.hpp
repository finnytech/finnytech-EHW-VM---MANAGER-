#pragma once
#include "hardware_bus.hpp"

typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;

struct EHW_PCIe_Root {
    static EHW_PCIe_Root* global_instance;

    EHW_PCIe_Root() {}

    // Simulates O(1) ECAM PCIe configuration space reads.
    // In a real system, the OS maps a 256MB region to access this.
    uint32_t read_config_space(uint8_t bus, uint8_t device, uint8_t function, uint8_t offset) {
        // We simulate a graphics card at Bus 0, Device 1, Function 0
        if (bus == 0 && device == 1 && function == 0) {
            if (offset == 0x00) {
                // Return Vendor ID (0x1234) and Device ID (0x5678) combined into 32 bits
                return 0x56781234;
            }
            if (offset == 0x10) {
                // Return Base Address Register (BAR) 0 for the VGA Framebuffer.
                // We'll place it at 0xFD000000 physical memory.
                return 0xFD000000;
            }
        }

        // We simulate the Virtio-Net Network Adapter at Bus 0, Device 2, Function 0
        if (bus == 0 && device == 2 && function == 0) {
            if (offset == 0x00) {
                // Return Vendor ID (0x1AF4) and Device ID (0x1000) combined into 32 bits
                return 0x10001AF4;
            }
        }

        // Return all 1s (0xFFFFFFFF) for unpopulated devices to signify "No Device Present"
        return 0xFFFFFFFF;
    }
};

EHW_PCIe_Root* EHW_PCIe_Root::global_instance = nullptr;
