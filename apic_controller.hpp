#pragma once
#include "hardware_bus.hpp"

struct EHW_IOAPIC {
    MainboardBus* bus;

    EHW_IOAPIC(MainboardBus* b) : bus(b) {}

    void route_irq(uint8_t irq_vector, uint32_t target_apic_id) {
        if (bus) {
            HardwareSignal sig;
            sig.source_id = 0x10A; // Arbitrary ID for IOAPIC
            sig.target_id = target_apic_id;
            sig.pin_id = PIN_HARDWARE_INTERRUPT;
            sig.payload = irq_vector;
            sig.voltage = 3.3f;
            sig.state = 1;

            bus->emit(sig);
        }
    }
};
