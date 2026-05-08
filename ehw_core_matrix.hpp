#pragma once
typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;

struct EHW_CoreMatrix {
    uint64_t instruction_pointer[60000];
    uint8_t core_state[60000];
    uint64_t registers_rax[60000];

    void batch_tick_cores(uint32_t delta_cycles) {
        #pragma clang loop vectorize(enable)
        for (int i = 0; i < 60000; ++i) {
            instruction_pointer[i] += delta_cycles;
            if (core_state[i] == 1) {
                registers_rax[i] += delta_cycles;
            }
        }
        // Memory barrier to prevent Clang from optimizing away the updates
        asm volatile("" : : : "memory");
    }
};
