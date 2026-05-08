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

    static EHW_CoreMatrix* global_instance;

    static void handle_signal(const HardwareSignal& sig) {
        if (sig.pin_id == PIN_SYS_CLK && sig.state == 1) {
            if (global_instance) {
                global_instance->batch_tick_cores(10000);
            }
        }
    }

    void batch_tick_cores(uint32_t delta_cycles) {
        // While processing we execute delta_cycles steps per core.
        #pragma clang loop vectorize(enable)
        for (int i = 0; i < 60000; ++i) {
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
