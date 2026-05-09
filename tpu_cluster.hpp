#pragma once
#include "hardware_bus.hpp"

struct EHW_TPUCluster {
    uint8_t tpu_state[70];
    uint64_t tensor_operations_count[70];

    static EHW_TPUCluster* global_instance;

    static void handle_signal(const HardwareSignal& sig) {
        if (sig.pin_id == PIN_SYS_CLK && sig.state == 1) {
            if (global_instance) {
                global_instance->process_tensors(10000);
            }
        }
    }

    void process_tensors(uint32_t delta_cycles) {
        #pragma clang loop vectorize(enable)
        for (int i = 0; i < 70; ++i) {
            if (tpu_state[i] == 1) {
                tensor_operations_count[i] += delta_cycles;
            }
        }
        // Memory barrier to prevent Clang from optimizing away the updates
        asm volatile("" : : : "memory");
    }
};
