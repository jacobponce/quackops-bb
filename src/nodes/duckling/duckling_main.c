/**
 * Duckling Node - End Device
 *
 * This is a simple end node that:
 * - Sends periodic beacon packets
 * - Can collect sensor data
 * - Can relay messages between Ducklings
 * - Minimal processing and routing logic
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
#define MY_NODE_ID "DUCK0001"
#define MAMA_NODE_ID "MAMA0001"  // Target Mama Duck

// Global variables
static uint32_t last_beacon_time = 0;
static uint32_t beacon_counter = 0;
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
 * Process a received packet
 */
void process_received_packet(void) {
    uint8_t payload_len = 0;
    uint8_t rx_start_addr = 0;
    uint8_t rx_buffer[CDP_MAX_PACKET_LEN];
    cdp_packet_t packet;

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

    // Check if packet is for this node
    if (!cdp_packet_is_for_me(&packet, MY_NODE_ID)) {
        DEBUG_PRINT("Packet not for this node, ignoring");
        return;
    }

    INFO_PRINT("Received packet:");
    print_packet_info(&packet);
    print_packet_status(&last_packet_status);

    // Process based on topic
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

    // Clear IRQ
    sx126x_clear_irq_status(IRQ_RX_DONE);
}

/**
 * Send a beacon packet
 */
void send_beacon(void) {
    cdp_packet_t packet;
    uint8_t tx_buffer[CDP_MAX_PACKET_LEN];
    uint8_t tx_len = 0;
    char data_string[64];

    // Create data payload
    snprintf(data_string, sizeof(data_string), "C:%lu T:%lu",
             beacon_counter, get_time_ms());

    INFO_PRINT("Sending beacon #%lu", beacon_counter);

    // Create status packet
    create_status_packet(&packet, MY_NODE_ID, MAMA_NODE_ID,
                        DUCK_TYPE_DUCKLING,
                        (uint8_t*)data_string, strlen(data_string));

    // Build packet into buffer
    if (cdp_packet_build(&packet, tx_buffer, &tx_len) != 0) {
        ERROR_PRINT("Failed to build packet");
        return;
    }

    // Set to standby mode before transmitting
    sx126x_set_standby(SX126X_STANDBY_RC);

    // Send packet
    if (sx126x_send_packet(tx_buffer, tx_len) != 0) {
        ERROR_PRINT("Failed to send packet");
        return;
    }

    DEBUG_PRINT("Beacon sent (%d bytes)", tx_len);

    // Wait for TX to complete (simple blocking wait)
    sleep_ms(100);

    beacon_counter++;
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
    INFO_PRINT("Duckling Node Starting");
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

    INFO_PRINT("Duckling node ready!");
    INFO_PRINT("=================================");

    // Main loop
    while (true) {
        uint32_t current_time = get_time_ms();

        // Check if it's time to send a beacon
        if (current_time - last_beacon_time >= BEACON_INTERVAL_MS) {
            // Disable interrupt briefly
            gpio_set_irq_enabled(LORA_PIN_DIO1, GPIO_IRQ_EDGE_RISE, false);

            // Send beacon
            send_beacon();

            // Re-enter RX mode
            sx126x_set_rx(0xFFFFFF);

            // Re-enable interrupt
            gpio_set_irq_enabled(LORA_PIN_DIO1, GPIO_IRQ_EDGE_RISE, true);

            last_beacon_time = current_time;
        }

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
