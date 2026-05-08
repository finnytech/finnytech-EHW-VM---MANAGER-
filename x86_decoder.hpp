#pragma once
#include "mmu_vram.hpp"

uint8_t fetch_byte(uint64_t physical_address) {
    if (EHW_MMU::global_instance) {
        // Trigger a memory read event for the MMU
        EHW_MMU::global_instance->handle_memory_io(physical_address, 0);
    }

    // For simulation, we always return a NOP (0x90) unless the address signifies an IO port
    // or known stub value. A real decoder would map the physical address through the MMU
    // page directory to fetch the byte.
    return 0x90;
}

void decode_and_execute(uint64_t* rip, uint64_t* rax) {
    uint8_t opcode = fetch_byte(*rip);

    switch (opcode) {
        case 0x90: // NOP (No Operation)
            (*rip)++;
            break;

        case 0xF4: // HLT (Halt)
            // Typically waits for an interrupt. For now, we simulate by doing nothing to RIP
            break;

        case 0xB8: // MOV eax, imm32 (Stub representation)
            // A real decoder would fetch the next 4 bytes. We simulate setting RAX and advancing RIP.
            *rax = 0xDEADBEEF;
            *rip += 5; // 1 byte opcode + 4 bytes immediate
            break;

        default:
            // Unknown/Unsupported Opcode. We advance the instruction pointer to prevent infinite loops on garbage.
            (*rip)++;
            break;
    }
}
