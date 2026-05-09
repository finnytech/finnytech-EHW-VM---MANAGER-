#pragma once
typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;

#include "hardware_bus.hpp"
#include "vmcs.hpp"
#include "vmexit_handler.hpp"

// Forward declare the decoder to break the include cycle
void decode_and_execute(struct EHW_CoreMatrix* core, int core_index);

struct EHW_CoreMatrix {
    uint8_t core_state[60000];
    uint64_t registers_rax[60000];
    uint8_t pending_irq[60000];
    EHW_VMCS vmcs[60000];

    static EHW_CoreMatrix* global_instance;

    EHW_CoreMatrix() {
        for (int i = 0; i < 60000; ++i) {
            pending_irq[i] = 0;
            // Ensure cores start halted until properly awakened via ACPI INIT/SIPI or Broadcast
            core_state[i] = 0;
            vmcs[i].guest_rip = 0xFFFFFFF0;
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
                    decode_and_execute(this, i);
                }
            }
        }
        // Memory barrier to prevent Clang from optimizing away the updates
        asm volatile("" : : : "memory");
    }
};

#include "virtio_net.hpp"

// Implement handle_vmexit inline here so it sees EHW_CoreMatrix definition
inline void handle_vmexit(uint32_t exit_reason, uint64_t exit_qualification, EHW_CoreMatrix* core, int core_index) {
    if (!core) return;

    // Process the VMEXIT in VMX Root mode
    switch (exit_reason) {
        case EXIT_REASON_CPUID:
            // Simulate returning FinnyTech Hypervisor signature
            core->registers_rax[core_index] = 0x46696E6E; // "Finn"
            core->vmcs[core_index].guest_rip += 2; // CPUID is 2 bytes
            break;

        case EXIT_REASON_HLT:
            // Guest executed HLT (0xF4). Put core into halt state and advance RIP
            core->core_state[core_index] = 0;
            core->vmcs[core_index].guest_rip += 1;
            break;

        case EXIT_REASON_IO_INSTRUCTION:
            // Simulate Port I/O trap. For Phase 14, we intercept the network TX I/O port.
            if (EHW_VirtioNet::global_instance) {
                uint8_t dummy_packet[] = { 0x08, 0x00 }; // Mock ethernet frame
                EHW_VirtioNet::global_instance->route_packet_to_host(dummy_packet, sizeof(dummy_packet));
            }
            core->vmcs[core_index].guest_rip += 1; // Simplification
            break;

        default:
            // Unknown exit, just advance RIP to prevent infinite VMEXIT loop
            core->vmcs[core_index].guest_rip += 1;
            break;
    }

    // Silence warning about unused qualification stub
    (void)exit_qualification;
}

#include "x86_decoder.hpp"
