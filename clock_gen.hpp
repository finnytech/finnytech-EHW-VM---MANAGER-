#pragma once
#include "hardware_bus.hpp"

class ClockGenerator {
private:
    MainboardBus* bus;

public:
    ClockGenerator(MainboardBus* b) : bus(b) {}

    void tick() {
        if (bus) {
            HardwareSignal sig;
            sig.source_id = 2;
            sig.pin_id = PIN_SYS_CLK;
            sig.voltage = 3.3f;

            // High state
            sig.state = 1;
            bus->emit(sig);

            // Low state
            sig.state = 0;
            bus->emit(sig);
        }
    }
};
