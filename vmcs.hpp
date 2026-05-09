#pragma once

typedef unsigned long long uint64_t;
typedef unsigned int uint32_t;

struct EHW_VMCS {
    // Guest State Area
    uint64_t guest_rip;
    uint64_t guest_rsp;
    uint64_t guest_cr3;
    uint64_t guest_cr0;

    // Host State Area
    uint64_t host_rip;
    uint64_t host_rsp;
    uint64_t host_cr3;

    // Execution Control Fields
    uint32_t pin_based_vm_exec_control;
    uint32_t primary_proc_based_vm_exec_control;
    uint32_t secondary_proc_based_vm_exec_control;

    // VM-Exit Information Fields
    uint32_t vm_exit_reason;
    uint64_t exit_qualification;
};
