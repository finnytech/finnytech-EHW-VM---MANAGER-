#pragma once
#include "hardware_bus.hpp"

struct EHW_LPUNode {
    uint8_t lpu_state[50];
    uint64_t tokens_processed[50];

    static EHW_LPUNode* global_instance;

    static void handle_signal(const HardwareSignal& sig) {
        if (sig.pin_id == PIN_SYS_CLK && sig.state == 1) {
            if (global_instance) {
                global_instance->process_tokens(10000);
            }
        }
    }

    void process_tokens(uint32_t delta_cycles) {
        #pragma clang loop vectorize(enable)
        for (int i = 0; i < 50; ++i) {
            if (lpu_state[i] == 1) {
                tokens_processed[i] += delta_cycles;
            }
        }
        // Memory barrier to prevent Clang from optimizing away the updates
        asm volatile("" : : : "memory");
    }
};
