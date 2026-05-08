#pragma once
#include "hardware_bus.hpp"

typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;

struct EHW_NVMeController {
    uint8_t controller_state;
    uint64_t io_operations;

    static EHW_NVMeController* global_instance;

    EHW_NVMeController() : controller_state(0), io_operations(0) {}

    static void handle_signal(const HardwareSignal& sig) {
        if (sig.pin_id == PIN_STORAGE_IO && sig.state == 1) {
            if (global_instance) {
                global_instance->io_operations++;
                asm volatile("" : : : "memory");
            }
        }
    }
};
