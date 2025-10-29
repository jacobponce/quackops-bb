/**
 * Papa Duck Node - Network Controller
 *
 * This is the network controller that:
 * - Receives packets from Mama Ducks and Ducklings
 * - Acts as the final destination for network packets
 * - Logs all received data
 * - Can send control messages (future)
 * - Monitors network health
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
#define MY_NODE_ID "PAPA0001"

// Global variables
static uint32_t packets_received = 0;
static uint32_t last_stats_time = 0;
static sx126x_packet_status_t last_packet_status;

// RX interrupt flag
static volatile bool packet_received = false;

// Packet log structure
typedef struct {
    char suid[CDP_SUID_LEN + 1];
    uint32_t count;
    int16_t last_rssi;
    int8_t last_snr;
    uint8_t last_hop_count;
    uint32_t last_seen_time;
} node_stats_t;

#define MAX_NODES 16
static node_stats_t node_stats[MAX_NODES];
static uint8_t node_count = 0;

/**
 * Update statistics for a node
 */
void update_node_stats(const cdp_packet_t* packet, const sx126x_packet_status_t* status) {
    // Find existing node or add new one
    int idx = -1;
    for (int i = 0; i < node_count; i++) {
        if (strcmp(node_stats[i].suid, packet->suid) == 0) {
            idx = i;
            break;
        }
    }

    if (idx == -1 && node_count < MAX_NODES) {
        // Add new node
        idx = node_count;
        strncpy(node_stats[idx].suid, packet->suid, CDP_SUID_LEN);
        node_stats[idx].suid[CDP_SUID_LEN] = '\0';
        node_stats[idx].count = 0;
        node_count++;
    }

    if (idx >= 0) {
        // Update statistics
        node_stats[idx].count++;
        node_stats[idx].last_rssi = status->rssi;
        node_stats[idx].last_snr = status->snr;
        node_stats[idx].last_hop_count = packet->hop_count;
        node_stats[idx].last_seen_time = get_time_ms();
    }
}

/**
 * Print network statistics
 */
void print_network_stats(void) {
    INFO_PRINT("=== Network Statistics ===");
    INFO_PRINT("Total packets received: %lu", packets_received);
    INFO_PRINT("Active nodes: %d", node_count);

    for (int i = 0; i < node_count; i++) {
        INFO_PRINT("  Node %s: %lu pkts, RSSI=%d dBm, SNR=%d dB, Hops=%d",
                  node_stats[i].suid,
                  node_stats[i].count,
                  node_stats[i].last_rssi,
                  node_stats[i].last_snr,
                  node_stats[i].last_hop_count);
    }
    INFO_PRINT("==========================");
}

/**
 * GPIO interrupt handler for packet reception
 */
void rx_interrupt_handler(uint gpio, uint32_t events) {
    if (gpio == LORA_PIN_DIO1) {
        packet_received = true;
    }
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
        return;
    }

    INFO_PRINT("=================================");
    INFO_PRINT("Received packet #%lu:", packets_received);
    print_packet_info(&packet);
    print_packet_status(&last_packet_status);
    INFO_PRINT("=================================");

    // Update node statistics
    update_node_stats(&packet, &last_packet_status);

    // Process based on topic
    switch (packet.topic) {
        case CDP_TOPIC_STATUS:
            DEBUG_PRINT("Status packet from %s", packet.suid);
            // Log the data
            if (packet.data_len > 0) {
                printf("  Data content: %.*s\n", packet.data_len, packet.data);
            }
            break;

        case CDP_TOPIC_CONTROL:
            DEBUG_PRINT("Control packet (not implemented yet)");
            break;

        default:
            DEBUG_PRINT("Unknown topic: 0x%02X", packet.topic);
            break;
    }

    // Clear IRQ
    sx126x_clear_irq_status(IRQ_RX_DONE);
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
    INFO_PRINT("Papa Duck Node Starting");
    INFO_PRINT("Node ID: %s", MY_NODE_ID);
    INFO_PRINT("Network Controller");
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

    INFO_PRINT("Papa Duck node ready!");
    INFO_PRINT("Listening for network traffic...");
    INFO_PRINT("=================================");

    last_stats_time = get_time_ms();

    // Main loop
    while (true) {
        uint32_t current_time = get_time_ms();

        // Check if packet was received
        if (packet_received) {
            packet_received = false;

            // Process the packet
            process_received_packet();

            // Re-enter RX mode
            sx126x_set_rx(0xFFFFFF);
        }

        // Print network statistics every 30 seconds
        if (current_time - last_stats_time >= 30000) {
            print_network_stats();
            last_stats_time = current_time;
        }

        // Small delay to prevent busy-waiting
        sleep_ms(10);
    }

    return 0;
}
