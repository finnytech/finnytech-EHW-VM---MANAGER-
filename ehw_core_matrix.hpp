#pragma once
typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;

#include "hardware_bus.hpp"
#include "x86_decoder.hpp"

struct EHW_CoreMatrix {
    uint64_t instruction_pointer[60000];
    uint8_t core_state[60000];
    uint64_t registers_rax[60000];
    uint8_t pending_irq[60000];

    static EHW_CoreMatrix* global_instance;

    EHW_CoreMatrix() {
        for (int i = 0; i < 60000; ++i) {
            pending_irq[i] = 0;
            // Ensure cores start halted until properly awakened via ACPI INIT/SIPI or Broadcast
            core_state[i] = 0;
        }
    }

    static void handle_signal(const HardwareSignal& sig) {
        if (global_instance) {
            if (sig.pin_id == PIN_SYS_CLK && sig.state == 1) {
                global_instance->batch_tick_cores(10000);
            } else if (sig.pin_id == PIN_HARDWARE_INTERRUPT && sig.state == 1) {
                if (sig.target_id == 0xFFFFFFFF) {
                    // O(1) Broadcast logic via vectorization
                    #pragma clang loop vectorize(enable)
                    for (int i = 0; i < 60000; ++i) {
                        global_instance->pending_irq[i] = sig.payload & 0xFF;
                    }
                } else if (sig.target_id < 60000) {
                    // Precise targeting with bounds checking
                    global_instance->pending_irq[sig.target_id] = sig.payload & 0xFF;
                }
                asm volatile("" : : : "memory");
            }
        }
    }

    void batch_tick_cores(uint32_t delta_cycles) {
        // While processing we execute delta_cycles steps per core.
        #pragma clang loop vectorize(enable)
        for (int i = 0; i < 60000; ++i) {
            // Wake up logic
            if (core_state[i] == 0 && pending_irq[i] > 0) {
                core_state[i] = 1;
                pending_irq[i] = 0;
            }

            // Execution logic
            if (core_state[i] == 1) {
                for (uint32_t cycle = 0; cycle < delta_cycles; ++cycle) {
                    decode_and_execute(&instruction_pointer[i], &registers_rax[i]);
                }
            }
        }
        // Memory barrier to prevent Clang from optimizing away the updates
        asm volatile("" : : : "memory");
    }
};
