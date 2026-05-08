#pragma once
#include "hardware_bus.hpp"

class PSU {
private:
    MainboardBus* bus;

public:
    PSU(MainboardBus* b) : bus(b) {}

    void turn_on() {
        if (bus) {
            HardwareSignal sig;
            sig.source_id = 1;
            sig.pin_id = PIN_POWER_GOOD;
            sig.voltage = 12.0f;
            sig.state = 1;
            bus->emit(sig);
        }
    }
};
