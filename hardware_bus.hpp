#pragma once

typedef unsigned int uint32_t;
typedef unsigned char uint8_t;

enum PinID {
    PIN_POWER_GOOD = 1,
    PIN_SYS_CLK = 2,
    PIN_MEM_READ = 3,
    PIN_MEM_WRITE = 4,
    PIN_STORAGE_IO = 5,
    PIN_HARDWARE_INTERRUPT = 6,
    PIN_NET_TX = 7,
    PIN_NET_RX = 8
};

struct HardwareSignal {
    uint32_t source_id;
    uint32_t target_id;
    uint32_t pin_id;
    uint32_t payload;
    float voltage;
    uint8_t state;
};

typedef void (*SignalSubscriber)(const HardwareSignal&);

class MainboardBus {
private:
    SignalSubscriber subscribers[10];
    int subscriber_count;

public:
    MainboardBus() : subscriber_count(0) {
        for (int i = 0; i < 10; ++i) {
            subscribers[i] = nullptr;
        }
    }

    void subscribe(SignalSubscriber sub) {
        if (subscriber_count < 10) {
            subscribers[subscriber_count++] = sub;
        }
    }

    void emit(const HardwareSignal& signal) {
        for (int i = 0; i < subscriber_count; ++i) {
            if (subscribers[i]) {
                subscribers[i](signal);
            }
        }
    }
};
