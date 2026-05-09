#pragma once
#include "hardware_bus.hpp"

typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
typedef unsigned int uint32_t;
typedef unsigned short uint16_t;

struct NetworkPacket {
    uint8_t data[1514]; // Max Ethernet frame size
    uint16_t length;
};

struct EHW_VirtioNet {
    uint8_t mac_address[6];

    // Circular ring buffers relying on 256 uint8 overflow mapping for O(1) logic
    NetworkPacket tx_buffer[256];
    NetworkPacket rx_buffer[256];

    uint8_t tx_head;
    uint8_t tx_tail;

    uint8_t rx_head;
    uint8_t rx_tail;

    MainboardBus* bus;
    static EHW_VirtioNet* global_instance;

    EHW_VirtioNet() : tx_head(0), tx_tail(0), rx_head(0), rx_tail(0), bus(nullptr) {
        // Mock MAC address: 52:54:00:12:34:56 (Common Virtio MAC)
        mac_address[0] = 0x52;
        mac_address[1] = 0x54;
        mac_address[2] = 0x00;
        mac_address[3] = 0x12;
        mac_address[4] = 0x34;
        mac_address[5] = 0x56;
    }

    void connect_bus(MainboardBus* b) {
        bus = b;
    }

    void transmit_packet(uint8_t* packet_data, uint16_t length) {
        if (length > 1514) length = 1514;

        tx_buffer[tx_head].length = length;
        for (uint16_t i = 0; i < length; ++i) {
            tx_buffer[tx_head].data[i] = packet_data[i];
        }
        tx_head++;

        if (bus) {
            HardwareSignal sig;
            sig.source_id = 0x1AF4; // Virtio Vendor ID
            sig.target_id = 0;
            sig.pin_id = PIN_NET_TX;
            sig.payload = length;
            sig.voltage = 3.3f;
            sig.state = 1;
            bus->emit(sig);
        }
    }

    void route_packet_to_host(uint8_t* payload, uint32_t length) {
        // Stub: This simulates writing a raw packet directly onto the hardware bus
        // to be caught by the hypervisor host system (the Web Backend).
        if (bus) {
            HardwareSignal sig;
            sig.source_id = 0x1AF4;
            sig.target_id = 0;
            sig.pin_id = PIN_NET_TX;
            // A real system would use DMA pointers. We use payload length for simulation.
            sig.payload = length;
            sig.voltage = 3.3f;
            sig.state = 1;
            bus->emit(sig);
        }

        volatile const uint8_t* dummy = payload;
        (void)dummy;
        asm volatile("" : : : "memory");
    }

    static void handle_signal(const HardwareSignal& sig) {
        if (global_instance) {
            if (sig.pin_id == PIN_NET_RX && sig.state == 1) {
                // Incoming packet simulation
                global_instance->rx_buffer[global_instance->rx_head].length = 64; // Mock length
                global_instance->rx_head++;

                // Fire IRQ 11 to IOAPIC to notify guest OS
                HardwareSignal irq_sig;
                irq_sig.source_id = 0x1AF4;
                irq_sig.target_id = 0xFFFFFFFF; // Broadcast
                irq_sig.pin_id = PIN_HARDWARE_INTERRUPT;
                irq_sig.payload = 11; // IRQ 11
                irq_sig.voltage = 3.3f;
                irq_sig.state = 1;
                global_instance->bus->emit(irq_sig);
            }
        }
    }
};

EHW_VirtioNet* EHW_VirtioNet::global_instance = nullptr;
