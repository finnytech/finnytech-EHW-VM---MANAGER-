#pragma once

#include <cstdint>

struct EHW_CoreMatrix {
    uint64_t instruction_pointer[60000];
    uint8_t core_state[60000];
    uint64_t registers_rax[60000];

    void batch_tick_cores(uint32_t delta_cycles) {
        #pragma clang loop vectorize(enable)
        for (int i = 0; i < 60000; ++i) {
            instruction_pointer[i] += delta_cycles;
            registers_rax[i] += delta_cycles;
            core_state[i] = 1;
        }
        asm volatile("" : : : "memory");
    }
};
