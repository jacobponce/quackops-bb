#ifndef SX126X_H
#define SX126X_H

#include "sx126x_defs.h"
#include <stdint.h>

// Hardware Configuration Structure
typedef struct {
    // SPI Configuration
    void* spi_inst;           // SPI instance (e.g., spi0, spi1)
    uint8_t pin_miso;         // MISO pin
    uint8_t pin_mosi;         // MOSI pin
    uint8_t pin_sck;          // SCK pin
    uint8_t pin_nss;          // NSS (chip select) pin

    // Control Pins
    uint8_t pin_nrst;         // RESET pin
    uint8_t pin_busy;         // BUSY pin
    uint8_t pin_dio1;         // DIO1 pin (interrupt)

    // Transceiver Type
    uint8_t is_sx1262;        // 1 for SX1262, 0 for SX1261
} sx126x_hw_config_t;

// LoRa Configuration Structure
typedef struct {
    uint32_t frequency;       // Frequency in Hz (e.g., 915000000)
    uint8_t spreading_factor; // SF7-SF12
    uint8_t bandwidth;        // LORA_BW_xxx
    uint8_t coding_rate;      // LORA_CR_4_x
    uint8_t preamble_length;  // Preamble length in symbols
    uint8_t header_type;      // PKT_EXPLICIT_HDR or PKT_IMPLICIT_HDR
    uint8_t crc_type;         // PKT_CRC_ON or PKT_CRC_OFF
    int8_t tx_power;          // TX power in dBm (-9 to +22)
} sx126x_lora_config_t;

// Packet Status Structure
typedef struct {
    int16_t rssi;             // RSSI in dBm
    int8_t snr;               // SNR in dB
    int8_t signal_rssi;       // Signal RSSI in dBm
} sx126x_packet_status_t;

// Function Prototypes

/**
 * Initialize the SX126x transceiver
 * @param hw_config Hardware configuration
 * @return 0 on success, -1 on error
 */
int sx126x_init(const sx126x_hw_config_t* hw_config);

/**
 * Reset the transceiver
 * @return 0 on success, -1 on error
 */
int sx126x_reset(void);

/**
 * Set the transceiver to standby mode
 * @param standby_mode SX126X_STANDBY_RC or SX126X_STANDBY_XOSC
 * @return 0 on success, -1 on error
 */
int sx126x_set_standby(uint8_t standby_mode);

/**
 * Configure LoRa modulation parameters
 * @param config LoRa configuration
 * @return 0 on success, -1 on error
 */
int sx126x_configure_lora(const sx126x_lora_config_t* config);

/**
 * Set RF frequency
 * @param frequency Frequency in Hz
 * @return 0 on success, -1 on error
 */
int sx126x_set_rf_frequency(uint32_t frequency);

/**
 * Set spreading factor
 * @param sf Spreading factor (LORA_SF_7 to LORA_SF_12)
 * @return 0 on success, -1 on error
 */
int sx126x_set_spreading_factor(uint8_t sf);

/**
 * Set bandwidth
 * @param bw Bandwidth (LORA_BW_125, LORA_BW_250, LORA_BW_500)
 * @return 0 on success, -1 on error
 */
int sx126x_set_bandwidth(uint8_t bw);

/**
 * Set coding rate
 * @param cr Coding rate (LORA_CR_4_5 to LORA_CR_4_8)
 * @return 0 on success, -1 on error
 */
int sx126x_set_coding_rate(uint8_t cr);

/**
 * Configure DIO IRQ parameters
 * @param irq_mask IRQ mask (which interrupts to enable)
 * @param dio1_mask DIO1 interrupt mask
 * @param dio2_mask DIO2 interrupt mask
 * @param dio3_mask DIO3 interrupt mask
 * @return 0 on success, -1 on error
 */
int sx126x_set_dio_irq_params(uint16_t irq_mask, uint16_t dio1_mask,
                               uint16_t dio2_mask, uint16_t dio3_mask);

/**
 * Get IRQ status
 * @param irq_status Output: current IRQ status
 * @return 0 on success, -1 on error
 */
int sx126x_get_irq_status(uint16_t* irq_status);

/**
 * Clear IRQ status
 * @param irq_mask IRQ mask to clear
 * @return 0 on success, -1 on error
 */
int sx126x_clear_irq_status(uint16_t irq_mask);

/**
 * Enter RX mode
 * @param timeout Timeout in milliseconds (0xFFFFFF for continuous)
 * @return 0 on success, -1 on error
 */
int sx126x_set_rx(uint32_t timeout);

/**
 * Transmit a packet
 * @param data Data buffer
 * @param length Data length
 * @return 0 on success, -1 on error
 */
int sx126x_send_packet(const uint8_t* data, uint8_t length);

/**
 * Get RX buffer status
 * @param payload_length Output: received payload length
 * @param rx_start_buffer Output: RX buffer start address
 * @return 0 on success, -1 on error
 */
int sx126x_get_rx_buffer_status(uint8_t* payload_length, uint8_t* rx_start_buffer);

/**
 * Read data from RX buffer
 * @param offset Buffer offset
 * @param data Output buffer
 * @param length Number of bytes to read
 * @return 0 on success, -1 on error
 */
int sx126x_read_buffer(uint8_t offset, uint8_t* data, uint8_t length);

/**
 * Get packet status (RSSI, SNR)
 * @param status Output: packet status
 * @return 0 on success, -1 on error
 */
int sx126x_get_packet_status(sx126x_packet_status_t* status);

/**
 * Check if BUSY pin is high
 * @return 1 if busy, 0 if not busy
 */
int sx126x_is_busy(void);

/**
 * Wait for BUSY pin to go low
 * @param timeout_ms Timeout in milliseconds
 * @return 0 on success, -1 on timeout
 */
int sx126x_wait_on_busy(uint32_t timeout_ms);

/**
 * Write a command to the transceiver
 * @param cmd Command byte
 * @param data Command data
 * @param length Data length
 * @return 0 on success, -1 on error
 */
int sx126x_write_command(uint8_t cmd, const uint8_t* data, uint8_t length);

/**
 * Read data from the transceiver
 * @param cmd Command byte
 * @param data Output buffer
 * @param length Number of bytes to read
 * @return 0 on success, -1 on error
 */
int sx126x_read_command(uint8_t cmd, uint8_t* data, uint8_t length);

#endif // SX126X_H
