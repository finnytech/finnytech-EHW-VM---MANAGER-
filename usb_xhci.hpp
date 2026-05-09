#pragma once
#include "hardware_bus.hpp"

typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;

struct MouseEvent {
    int dx;
    int dy;
    uint8_t btns;
};

struct EHW_USB_Controller {
    uint8_t kb_buffer[256];
    MouseEvent mouse_buffer[256];

    uint8_t kb_head;
    uint8_t kb_tail;

    uint8_t mouse_head;
    uint8_t mouse_tail;

    MainboardBus* bus;
    static EHW_USB_Controller* global_instance;

    EHW_USB_Controller() : kb_head(0), kb_tail(0), mouse_head(0), mouse_tail(0), bus(nullptr) {}

    void connect_bus(MainboardBus* b) {
        bus = b;
    }

    void inject_keypress(uint8_t scancode) {
        kb_buffer[kb_head++] = scancode; // Relies on 256 uint8 overflow wrapping

        if (bus) {
            HardwareSignal sig;
            sig.source_id = 0x20U; // Arbitrary USB controller ID
            sig.target_id = 0xFFFFFFFF; // Broadcast to wake up a core
            sig.pin_id = PIN_HARDWARE_INTERRUPT;
            sig.payload = 1; // IRQ 1 for Keyboard
            sig.voltage = 3.3f;
            sig.state = 1;
            bus->emit(sig);
        }
    }

    void inject_mouse(int dx, int dy, uint8_t buttons) {
        mouse_buffer[mouse_head].dx = dx;
        mouse_buffer[mouse_head].dy = dy;
        mouse_buffer[mouse_head].btns = buttons;
        mouse_head++; // Overflow wraps around correctly

        if (bus) {
            HardwareSignal sig;
            sig.source_id = 0x20U;
            sig.target_id = 0xFFFFFFFF; // Broadcast to wake cores
            sig.pin_id = PIN_HARDWARE_INTERRUPT;
            sig.payload = 12; // IRQ 12 for PS/2 / USB Mouse emulation
            sig.voltage = 3.3f;
            sig.state = 1;
            bus->emit(sig);
        }
    }
};

EHW_USB_Controller* EHW_USB_Controller::global_instance = nullptr;
