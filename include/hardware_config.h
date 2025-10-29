#ifndef HARDWARE_CONFIG_H
#define HARDWARE_CONFIG_H

#include "sx126x.h"
#include "hardware/spi.h"

// Quackerboard Pin Definitions
// These are typical pin assignments for RP2040 with SX126x
// Adjust based on actual Quackerboard schematic

// SPI Configuration
#define LORA_SPI_INST       spi1
#define LORA_SPI_BAUDRATE   1000000  // 1 MHz

// SPI Pins
#define LORA_PIN_MISO       12
#define LORA_PIN_MOSI       11
#define LORA_PIN_SCK        10
#define LORA_PIN_NSS        13

// Control Pins
#define LORA_PIN_NRST       14
#define LORA_PIN_BUSY       15
#define LORA_PIN_DIO1       16

// Transceiver Type
#define LORA_IS_SX1262      1  // Set to 0 for SX1261

// Default LoRa Configuration
#define DEFAULT_FREQUENCY       915000000   // 915 MHz (North America)
#define DEFAULT_SPREADING_FACTOR LORA_SF_7  // SF7 for higher data rate
#define DEFAULT_BANDWIDTH       LORA_BW_125 // 125 kHz
#define DEFAULT_CODING_RATE     LORA_CR_4_5 // 4/5 coding rate
#define DEFAULT_PREAMBLE_LENGTH 12          // 12 symbols
#define DEFAULT_HEADER_TYPE     PKT_EXPLICIT_HDR
#define DEFAULT_CRC_TYPE        PKT_CRC_ON
#define DEFAULT_TX_POWER        14          // 14 dBm

// Beacon Configuration
#define BEACON_INTERVAL_MS      5000        // 5 seconds between beacons

// Network Configuration
#define MAX_RETRY_COUNT         3           // Max retries for packet transmission

/**
 * Initialize the default hardware configuration for Quackerboard
 * @param hw_config Output: hardware configuration structure
 */
static inline void init_default_hw_config(sx126x_hw_config_t* hw_config) {
    hw_config->spi_inst = LORA_SPI_INST;
    hw_config->pin_miso = LORA_PIN_MISO;
    hw_config->pin_mosi = LORA_PIN_MOSI;
    hw_config->pin_sck = LORA_PIN_SCK;
    hw_config->pin_nss = LORA_PIN_NSS;
    hw_config->pin_nrst = LORA_PIN_NRST;
    hw_config->pin_busy = LORA_PIN_BUSY;
    hw_config->pin_dio1 = LORA_PIN_DIO1;
    hw_config->is_sx1262 = LORA_IS_SX1262;
}

/**
 * Initialize the default LoRa configuration
 * @param lora_config Output: LoRa configuration structure
 */
static inline void init_default_lora_config(sx126x_lora_config_t* lora_config) {
    lora_config->frequency = DEFAULT_FREQUENCY;
    lora_config->spreading_factor = DEFAULT_SPREADING_FACTOR;
    lora_config->bandwidth = DEFAULT_BANDWIDTH;
    lora_config->coding_rate = DEFAULT_CODING_RATE;
    lora_config->preamble_length = DEFAULT_PREAMBLE_LENGTH;
    lora_config->header_type = DEFAULT_HEADER_TYPE;
    lora_config->crc_type = DEFAULT_CRC_TYPE;
    lora_config->tx_power = DEFAULT_TX_POWER;
}

#endif // HARDWARE_CONFIG_H
