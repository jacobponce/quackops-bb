/**
 * Mama Duck Node - Repeater
 *
 * This is a repeater node that:
 * - Receives packets from Ducklings and other Mama Ducks
 * - Forwards packets toward the Papa Duck
 * - Increments hop count for relayed packets
 * - Enforces MAX_HOPS limit
 */

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <stdio.h>
#include <string.h>

#include "sx126x.h"
#include "cdp_packet.h"
#include "hardware_config.h"
#include "common_utils.h"

// Node Configuration
#define MY_NODE_ID "MAMA0001"
#define PAPA_NODE_ID "PAPA0001"  // Target Papa Duck

// Global variables
static uint32_t packets_received = 0;
static uint32_t packets_relayed = 0;
static uint32_t packets_dropped = 0;
static sx126x_packet_status_t last_packet_status;

// RX interrupt flag
static volatile bool packet_received = false;

/**
 * GPIO interrupt handler for packet reception
 */
void rx_interrupt_handler(uint gpio, uint32_t events) {
    if (gpio == LORA_PIN_DIO1) {
        packet_received = true;
    }
}

/**
 * Relay a packet to Papa Duck
 */
void relay_packet(cdp_packet_t* packet) {
    uint8_t tx_buffer[CDP_MAX_PACKET_LEN];
    uint8_t tx_len = 0;

    // Check hop count limit
    if (packet->hop_count >= MAX_HOPS) {
        ERROR_PRINT("Max hops reached, dropping packet");
        packets_dropped++;
        return;
    }

    // Increment hop count
    if (cdp_packet_increment_hops(packet) != 0) {
        ERROR_PRINT("Failed to increment hop count");
        packets_dropped++;
        return;
    }

    INFO_PRINT("Relaying packet from %s (hop %d)", packet->suid, packet->hop_count);

    // Build packet into buffer (CRC will be recalculated)
    if (cdp_packet_build(packet, tx_buffer, &tx_len) != 0) {
        ERROR_PRINT("Failed to build packet for relay");
        packets_dropped++;
        return;
    }

    // Set to standby mode before transmitting
    sx126x_set_standby(SX126X_STANDBY_RC);

    // Send packet
    if (sx126x_send_packet(tx_buffer, tx_len) != 0) {
        ERROR_PRINT("Failed to send relayed packet");
        packets_dropped++;
        return;
    }

    DEBUG_PRINT("Packet relayed (%d bytes)", tx_len);

    // Wait for TX to complete (simple blocking wait)
    sleep_ms(100);

    packets_relayed++;
}

/**
 * Process a received packet
 */
void process_received_packet(void) {
    uint8_t payload_len = 0;
    uint8_t rx_start_addr = 0;
    uint8_t rx_buffer[CDP_MAX_PACKET_LEN];
    cdp_packet_t packet;

    packets_received++;

    // Get RX buffer status
    if (sx126x_get_rx_buffer_status(&payload_len, &rx_start_addr) != 0) {
        ERROR_PRINT("Failed to get RX buffer status");
        return;
    }

    // Read packet from buffer
    if (sx126x_read_buffer(rx_start_addr, rx_buffer, payload_len) != 0) {
        ERROR_PRINT("Failed to read RX buffer");
        return;
    }

    // Get packet status (RSSI, SNR)
    sx126x_get_packet_status(&last_packet_status);

    // Parse CDP packet
    if (cdp_packet_parse(rx_buffer, payload_len, &packet) != 0) {
        ERROR_PRINT("Failed to parse CDP packet (CRC error or malformed)");
        packets_dropped++;
        return;
    }

    INFO_PRINT("Received packet:");
    print_packet_info(&packet);
    print_packet_status(&last_packet_status);

    // Check if this is a broadcast or addressed to this node
    bool is_for_me = cdp_packet_is_for_me(&packet, MY_NODE_ID);

    if (is_for_me) {
        // Process packet based on topic
        switch (packet.topic) {
            case CDP_TOPIC_STATUS:
                DEBUG_PRINT("Status packet from %s", packet.suid);
                break;

            case CDP_TOPIC_CONTROL:
                DEBUG_PRINT("Control packet (not implemented yet)");
                break;

            default:
                DEBUG_PRINT("Unknown topic: 0x%02X", packet.topic);
                break;
        }
    }

    // Mama Duck relays all packets (broadcast or addressed to others)
    // Skip packets from Papa Duck to avoid loops
    if (strcmp(packet.suid, PAPA_NODE_ID) != 0) {
        relay_packet(&packet);
    } else {
        DEBUG_PRINT("Packet from Papa Duck, not relaying");
    }

    // Clear IRQ
    sx126x_clear_irq_status(IRQ_RX_DONE);

    // Print statistics periodically
    if (packets_received % 10 == 0) {
        INFO_PRINT("Stats: RX=%lu, Relayed=%lu, Dropped=%lu",
                  packets_received, packets_relayed, packets_dropped);
    }
}

/**
 * Main function
 */
int main() {
    sx126x_hw_config_t hw_config;
    sx126x_lora_config_t lora_config;

    // Initialize stdio for USB serial
    stdio_init_all();
    sleep_ms(2000);  // Wait for USB to stabilize

    INFO_PRINT("=================================");
    INFO_PRINT("Mama Duck Node Starting");
    INFO_PRINT("Node ID: %s", MY_NODE_ID);
    INFO_PRINT("=================================");

    // Initialize hardware configuration
    init_default_hw_config(&hw_config);
    init_default_lora_config(&lora_config);

    // Initialize SX126x
    INFO_PRINT("Initializing SX126x...");
    if (sx126x_init(&hw_config) != 0) {
        ERROR_PRINT("Failed to initialize SX126x");
        while (1) {
            sleep_ms(1000);
        }
    }
    INFO_PRINT("SX126x initialized");

    // Configure LoRa parameters
    INFO_PRINT("Configuring LoRa...");
    if (sx126x_configure_lora(&lora_config) != 0) {
        ERROR_PRINT("Failed to configure LoRa");
        while (1) {
            sleep_ms(1000);
        }
    }
    INFO_PRINT("LoRa configured: %lu Hz, SF%d, BW=%d kHz",
              lora_config.frequency, lora_config.spreading_factor,
              lora_config.bandwidth == LORA_BW_125 ? 125 :
              lora_config.bandwidth == LORA_BW_250 ? 250 : 500);

    // Configure DIO1 interrupt for RX
    INFO_PRINT("Setting up RX interrupt...");
    sx126x_set_dio_irq_params(IRQ_RX_DONE, IRQ_RX_DONE, 0x0000, 0x0000);

    // Set up GPIO interrupt handler
    gpio_set_irq_enabled_with_callback(LORA_PIN_DIO1,
                                       GPIO_IRQ_EDGE_RISE,
                                       true,
                                       rx_interrupt_handler);

    // Enter continuous RX mode
    sx126x_set_rx(0xFFFFFF);  // Continuous RX
    INFO_PRINT("Entering RX mode");

    INFO_PRINT("Mama Duck node ready!");
    INFO_PRINT("=================================");

    // Main loop
    while (true) {
        // Check if packet was received
        if (packet_received) {
            packet_received = false;

            // Process the packet
            process_received_packet();

            // Re-enter RX mode
            sx126x_set_rx(0xFFFFFF);
        }

        // Small delay to prevent busy-waiting
        sleep_ms(10);
    }

    return 0;
}
