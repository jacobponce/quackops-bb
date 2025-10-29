#include "sx126x.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <string.h>

// Global hardware configuration
static sx126x_hw_config_t hw_config;
static sx126x_lora_config_t current_lora_config;

// Helper: Wait for BUSY pin to go low
int sx126x_wait_on_busy(uint32_t timeout_ms) {
    uint32_t start = to_ms_since_boot(get_absolute_time());
    while (gpio_get(hw_config.pin_busy)) {
        if (to_ms_since_boot(get_absolute_time()) - start > timeout_ms) {
            return -1;  // Timeout
        }
        sleep_us(10);
    }
    return 0;
}

int sx126x_is_busy(void) {
    return gpio_get(hw_config.pin_busy) ? 1 : 0;
}

// Helper: Write command to SX126x
int sx126x_write_command(uint8_t cmd, const uint8_t* data, uint8_t length) {
    if (sx126x_wait_on_busy(1000) != 0) {
        return -1;
    }

    gpio_put(hw_config.pin_nss, 0);  // Assert CS
    sleep_us(1);

    spi_write_blocking((spi_inst_t*)hw_config.spi_inst, &cmd, 1);
    if (data != NULL && length > 0) {
        spi_write_blocking((spi_inst_t*)hw_config.spi_inst, data, length);
    }

    sleep_us(1);
    gpio_put(hw_config.pin_nss, 1);  // Deassert CS

    return 0;
}

// Helper: Read command from SX126x
int sx126x_read_command(uint8_t cmd, uint8_t* data, uint8_t length) {
    if (sx126x_wait_on_busy(1000) != 0) {
        return -1;
    }

    gpio_put(hw_config.pin_nss, 0);  // Assert CS
    sleep_us(1);

    spi_write_blocking((spi_inst_t*)hw_config.spi_inst, &cmd, 1);

    // Status byte (read and discard)
    uint8_t status;
    spi_read_blocking((spi_inst_t*)hw_config.spi_inst, 0x00, &status, 1);

    // Read actual data
    if (data != NULL && length > 0) {
        spi_read_blocking((spi_inst_t*)hw_config.spi_inst, 0x00, data, length);
    }

    sleep_us(1);
    gpio_put(hw_config.pin_nss, 1);  // Deassert CS

    return 0;
}

int sx126x_reset(void) {
    gpio_put(hw_config.pin_nrst, 0);
    sleep_ms(20);
    gpio_put(hw_config.pin_nrst, 1);
    sleep_ms(50);

    // Wait for BUSY to go low
    return sx126x_wait_on_busy(1000);
}

int sx126x_init(const sx126x_hw_config_t* config) {
    if (config == NULL) {
        return -1;
    }

    // Copy hardware configuration
    memcpy(&hw_config, config, sizeof(sx126x_hw_config_t));

    // Initialize SPI
    spi_init((spi_inst_t*)hw_config.spi_inst, 1000000);  // 1 MHz for now

    // Set up GPIO pins
    gpio_set_function(hw_config.pin_miso, GPIO_FUNC_SPI);
    gpio_set_function(hw_config.pin_mosi, GPIO_FUNC_SPI);
    gpio_set_function(hw_config.pin_sck, GPIO_FUNC_SPI);

    // NSS (CS) pin
    gpio_init(hw_config.pin_nss);
    gpio_set_dir(hw_config.pin_nss, GPIO_OUT);
    gpio_put(hw_config.pin_nss, 1);  // Deassert CS

    // RESET pin
    gpio_init(hw_config.pin_nrst);
    gpio_set_dir(hw_config.pin_nrst, GPIO_OUT);
    gpio_put(hw_config.pin_nrst, 1);

    // BUSY pin
    gpio_init(hw_config.pin_busy);
    gpio_set_dir(hw_config.pin_busy, GPIO_IN);

    // DIO1 pin (interrupt)
    gpio_init(hw_config.pin_dio1);
    gpio_set_dir(hw_config.pin_dio1, GPIO_IN);

    // Reset the transceiver
    if (sx126x_reset() != 0) {
        return -1;
    }

    // Set standby mode
    if (sx126x_set_standby(SX126X_STANDBY_RC) != 0) {
        return -1;
    }

    // Set packet type to LoRa
    uint8_t packet_type = SX126X_PACKET_TYPE_LORA;
    if (sx126x_write_command(SX126X_CMD_SET_PACKET_TYPE, &packet_type, 1) != 0) {
        return -1;
    }

    // Set regulator mode (DC-DC)
    uint8_t regulator_mode = SX126X_REGULATOR_DC_DC;
    sx126x_write_command(SX126X_CMD_SET_REGULATOR_MODE, &regulator_mode, 1);

    // Calibrate
    uint8_t calib_param = 0x7F;  // Calibrate all
    sx126x_write_command(SX126X_CMD_CALIBRATE, &calib_param, 1);
    sleep_ms(10);

    return 0;
}

int sx126x_set_standby(uint8_t standby_mode) {
    return sx126x_write_command(SX126X_CMD_SET_STANDBY, &standby_mode, 1);
}

int sx126x_set_rf_frequency(uint32_t frequency) {
    // Convert frequency to register value
    // fRF = (freq_reg * 32MHz) / 2^25
    // freq_reg = (frequency * 2^25) / 32MHz
    uint32_t freq_reg = (uint32_t)((uint64_t)frequency * (1 << 25) / 32000000);

    uint8_t buf[4];
    buf[0] = (freq_reg >> 24) & 0xFF;
    buf[1] = (freq_reg >> 16) & 0xFF;
    buf[2] = (freq_reg >> 8) & 0xFF;
    buf[3] = freq_reg & 0xFF;

    current_lora_config.frequency = frequency;
    return sx126x_write_command(SX126X_CMD_SET_RF_FREQUENCY, buf, 4);
}

int sx126x_set_spreading_factor(uint8_t sf) {
    current_lora_config.spreading_factor = sf;
    // Will be applied in configure_lora
    return 0;
}

int sx126x_set_bandwidth(uint8_t bw) {
    current_lora_config.bandwidth = bw;
    // Will be applied in configure_lora
    return 0;
}

int sx126x_set_coding_rate(uint8_t cr) {
    current_lora_config.coding_rate = cr;
    // Will be applied in configure_lora
    return 0;
}

int sx126x_configure_lora(const sx126x_lora_config_t* config) {
    if (config == NULL) {
        return -1;
    }

    // Save configuration
    memcpy(&current_lora_config, config, sizeof(sx126x_lora_config_t));

    // Set standby mode first
    sx126x_set_standby(SX126X_STANDBY_RC);

    // Set RF frequency
    sx126x_set_rf_frequency(config->frequency);

    // Set modulation parameters
    uint8_t mod_params[4];
    mod_params[0] = config->spreading_factor;
    mod_params[1] = config->bandwidth;
    mod_params[2] = config->coding_rate;
    mod_params[3] = 0x00;  // Low data rate optimize (0=off)
    sx126x_write_command(SX126X_CMD_SET_MODULATION_PARAMS, mod_params, 4);

    // Set packet parameters
    uint8_t pkt_params[6];
    pkt_params[0] = (config->preamble_length >> 8) & 0xFF;
    pkt_params[1] = config->preamble_length & 0xFF;
    pkt_params[2] = config->header_type;
    pkt_params[3] = 0xFF;  // Payload length (255 max)
    pkt_params[4] = config->crc_type;
    pkt_params[5] = LORA_IQ_STANDARD;
    sx126x_write_command(SX126X_CMD_SET_PACKET_PARAMS, pkt_params, 6);

    // Set buffer base addresses
    uint8_t buf_addrs[2] = {0x00, 0x00};  // TX base, RX base
    sx126x_write_command(SX126X_CMD_SET_BUFFER_BASE_ADDRESS, buf_addrs, 2);

    // Set TX parameters
    uint8_t tx_params[2];
    tx_params[0] = config->tx_power;
    tx_params[1] = 0x04;  // Ramp time (0x04 = 200us)
    sx126x_write_command(SX126X_CMD_SET_TX_PARAMS, tx_params, 2);

    // Configure PA
    uint8_t pa_config[4];
    if (hw_config.is_sx1262) {
        pa_config[0] = 0x04;  // paDutyCycle
        pa_config[1] = 0x07;  // hpMax
        pa_config[2] = 0x00;  // deviceSel (SX1262)
        pa_config[3] = 0x01;  // paLut
    } else {
        pa_config[0] = 0x02;  // paDutyCycle
        pa_config[1] = 0x02;  // hpMax
        pa_config[2] = 0x01;  // deviceSel (SX1261)
        pa_config[3] = 0x01;  // paLut
    }
    sx126x_write_command(SX126X_CMD_SET_PA_CONFIG, pa_config, 4);

    return 0;
}

int sx126x_set_dio_irq_params(uint16_t irq_mask, uint16_t dio1_mask,
                               uint16_t dio2_mask, uint16_t dio3_mask) {
    uint8_t buf[8];
    buf[0] = (irq_mask >> 8) & 0xFF;
    buf[1] = irq_mask & 0xFF;
    buf[2] = (dio1_mask >> 8) & 0xFF;
    buf[3] = dio1_mask & 0xFF;
    buf[4] = (dio2_mask >> 8) & 0xFF;
    buf[5] = dio2_mask & 0xFF;
    buf[6] = (dio3_mask >> 8) & 0xFF;
    buf[7] = dio3_mask & 0xFF;

    return sx126x_write_command(SX126X_CMD_SET_DIO_IRQ_PARAMS, buf, 8);
}

int sx126x_get_irq_status(uint16_t* irq_status) {
    uint8_t buf[2];
    if (sx126x_read_command(SX126X_CMD_GET_IRQ_STATUS, buf, 2) != 0) {
        return -1;
    }
    *irq_status = ((uint16_t)buf[0] << 8) | buf[1];
    return 0;
}

int sx126x_clear_irq_status(uint16_t irq_mask) {
    uint8_t buf[2];
    buf[0] = (irq_mask >> 8) & 0xFF;
    buf[1] = irq_mask & 0xFF;
    return sx126x_write_command(SX126X_CMD_CLEAR_IRQ_STATUS, buf, 2);
}

int sx126x_set_rx(uint32_t timeout) {
    uint8_t buf[3];
    buf[0] = (timeout >> 16) & 0xFF;
    buf[1] = (timeout >> 8) & 0xFF;
    buf[2] = timeout & 0xFF;
    return sx126x_write_command(SX126X_CMD_SET_RX, buf, 3);
}

int sx126x_send_packet(const uint8_t* data, uint8_t length) {
    if (data == NULL || length == 0 || length > 255) {
        return -1;
    }

    // Set standby mode
    sx126x_set_standby(SX126X_STANDBY_RC);

    // Write data to buffer
    if (sx126x_wait_on_busy(1000) != 0) {
        return -1;
    }

    gpio_put(hw_config.pin_nss, 0);
    sleep_us(1);

    uint8_t cmd = SX126X_CMD_WRITE_BUFFER;
    uint8_t offset = 0x00;
    spi_write_blocking((spi_inst_t*)hw_config.spi_inst, &cmd, 1);
    spi_write_blocking((spi_inst_t*)hw_config.spi_inst, &offset, 1);
    spi_write_blocking((spi_inst_t*)hw_config.spi_inst, data, length);

    sleep_us(1);
    gpio_put(hw_config.pin_nss, 1);

    // Update packet length in packet params
    uint8_t pkt_params[6];
    pkt_params[0] = (current_lora_config.preamble_length >> 8) & 0xFF;
    pkt_params[1] = current_lora_config.preamble_length & 0xFF;
    pkt_params[2] = current_lora_config.header_type;
    pkt_params[3] = length;  // Payload length
    pkt_params[4] = current_lora_config.crc_type;
    pkt_params[5] = LORA_IQ_STANDARD;
    sx126x_write_command(SX126X_CMD_SET_PACKET_PARAMS, pkt_params, 6);

    // Set TX mode (timeout = 0 means no timeout)
    uint8_t tx_buf[3] = {0x00, 0x00, 0x00};
    return sx126x_write_command(SX126X_CMD_SET_TX, tx_buf, 3);
}

int sx126x_get_rx_buffer_status(uint8_t* payload_length, uint8_t* rx_start_buffer) {
    uint8_t buf[2];
    if (sx126x_read_command(SX126X_CMD_GET_RX_BUFFER_STATUS, buf, 2) != 0) {
        return -1;
    }
    *payload_length = buf[0];
    *rx_start_buffer = buf[1];
    return 0;
}

int sx126x_read_buffer(uint8_t offset, uint8_t* data, uint8_t length) {
    if (data == NULL || length == 0) {
        return -1;
    }

    if (sx126x_wait_on_busy(1000) != 0) {
        return -1;
    }

    gpio_put(hw_config.pin_nss, 0);
    sleep_us(1);

    uint8_t cmd = SX126X_CMD_READ_BUFFER;
    spi_write_blocking((spi_inst_t*)hw_config.spi_inst, &cmd, 1);
    spi_write_blocking((spi_inst_t*)hw_config.spi_inst, &offset, 1);

    // Status byte (read and discard)
    uint8_t status;
    spi_read_blocking((spi_inst_t*)hw_config.spi_inst, 0x00, &status, 1);

    // Read data
    spi_read_blocking((spi_inst_t*)hw_config.spi_inst, 0x00, data, length);

    sleep_us(1);
    gpio_put(hw_config.pin_nss, 1);

    return 0;
}

int sx126x_get_packet_status(sx126x_packet_status_t* status) {
    uint8_t buf[3];
    if (sx126x_read_command(SX126X_CMD_GET_PACKET_STATUS, buf, 3) != 0) {
        return -1;
    }

    // Parse packet status
    status->rssi = -(int16_t)buf[0] / 2;  // RSSI in dBm
    status->snr = ((int8_t)buf[1]) / 4;    // SNR in dB
    status->signal_rssi = -(int16_t)buf[2] / 2;  // Signal RSSI in dBm

    return 0;
}
