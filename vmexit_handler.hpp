#pragma once

// Forward declare CoreMatrix to avoid circular dependencies
struct EHW_CoreMatrix;

// Standard Intel VT-x Exit Reasons
constexpr uint32_t EXIT_REASON_CPUID = 10;
constexpr uint32_t EXIT_REASON_HLT = 12;
constexpr uint32_t EXIT_REASON_IO_INSTRUCTION = 30;

void handle_vmexit(uint32_t exit_reason, uint64_t exit_qualification, EHW_CoreMatrix* core, int core_index);
