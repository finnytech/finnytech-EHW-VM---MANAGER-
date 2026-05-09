#pragma once
#include "mmu_vram.hpp"

uint8_t fetch_byte(uint64_t physical_address) {
    if (EHW_MMU::global_instance) {
        // Trigger a memory read event for the bus
        EHW_MMU::global_instance->handle_memory_io(physical_address, 0);

        // Fetch the actual mapped payload byte from the simulated ROM
        return EHW_MMU::global_instance->fetch_byte(physical_address);
    }
    return 0x90;
}

void decode_and_execute(EHW_CoreMatrix* core, int core_index) {
    if (!core) return;

    uint64_t current_rip = core->vmcs[core_index].guest_rip;
    uint8_t opcode = fetch_byte(current_rip);

    // If it's a privileged instruction, trap it to the VMEXIT handler.
    if (opcode == 0xF4) { // HLT
        handle_vmexit(EXIT_REASON_HLT, 0, core, core_index);
        return;
    }

    // Simulate reading a 2-byte opcode for CPUID
    if (opcode == 0x0F) {
        uint8_t next_byte = fetch_byte(current_rip + 1);
        if (next_byte == 0xA2) { // CPUID
            handle_vmexit(EXIT_REASON_CPUID, 0, core, core_index);
            return;
        }
    }

    // Normal Guest Execution (VMX Non-Root Mode)
    switch (opcode) {
        case 0x90: // NOP
            core->vmcs[core_index].guest_rip++;
            break;

        case 0xB8: // MOV eax, imm32
            core->registers_rax[core_index] = 0xDEADBEEF;
            core->vmcs[core_index].guest_rip += 5;
            break;

        default:
            // Unknown Opcode
            core->vmcs[core_index].guest_rip++;
            break;
    }
}
