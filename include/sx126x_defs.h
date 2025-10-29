#ifndef SX126X_DEFS_H
#define SX126X_DEFS_H

#include <stdint.h>

// SX126x Commands
#define SX126X_CMD_SET_SLEEP                0x84
#define SX126X_CMD_SET_STANDBY              0x80
#define SX126X_CMD_SET_FS                   0xC1
#define SX126X_CMD_SET_TX                   0x83
#define SX126X_CMD_SET_RX                   0x82
#define SX126X_CMD_STOP_TIMER_ON_PREAMBLE   0x9F
#define SX126X_CMD_SET_RX_DUTY_CYCLE        0x94
#define SX126X_CMD_SET_CAD                  0xC5
#define SX126X_CMD_SET_TX_CONTINUOUS_WAVE   0xD1
#define SX126X_CMD_SET_TX_INFINITE_PREAMBLE 0xD2
#define SX126X_CMD_SET_REGULATOR_MODE       0x96
#define SX126X_CMD_CALIBRATE                0x89
#define SX126X_CMD_CALIBRATE_IMAGE          0x98
#define SX126X_CMD_SET_PA_CONFIG            0x95
#define SX126X_CMD_SET_RX_TX_FALLBACK_MODE  0x93

// Configuration Commands
#define SX126X_CMD_WRITE_REGISTER           0x0D
#define SX126X_CMD_READ_REGISTER            0x1D
#define SX126X_CMD_WRITE_BUFFER             0x0E
#define SX126X_CMD_READ_BUFFER              0x1E

// DIO and IRQ Commands
#define SX126X_CMD_SET_DIO_IRQ_PARAMS       0x08
#define SX126X_CMD_GET_IRQ_STATUS           0x12
#define SX126X_CMD_CLEAR_IRQ_STATUS         0x02
#define SX126X_CMD_SET_DIO2_AS_RF_SWITCH    0x9D
#define SX126X_CMD_SET_DIO3_AS_TCXO_CTRL    0x97

// RF Modulation and Packet Commands
#define SX126X_CMD_SET_RF_FREQUENCY         0x86
#define SX126X_CMD_SET_PACKET_TYPE          0x8A
#define SX126X_CMD_GET_PACKET_TYPE          0x11
#define SX126X_CMD_SET_TX_PARAMS            0x8E
#define SX126X_CMD_SET_MODULATION_PARAMS    0x8B
#define SX126X_CMD_SET_PACKET_PARAMS        0x8C
#define SX126X_CMD_SET_CAD_PARAMS           0x88
#define SX126X_CMD_SET_BUFFER_BASE_ADDRESS  0x8F
#define SX126X_CMD_SET_LORA_SYMB_NUM_TIMEOUT 0xA0

// Status Commands
#define SX126X_CMD_GET_STATUS               0xC0
#define SX126X_CMD_GET_RX_BUFFER_STATUS     0x13
#define SX126X_CMD_GET_PACKET_STATUS        0x14
#define SX126X_CMD_GET_RSSI_INST            0x15
#define SX126X_CMD_GET_STATS                0x10
#define SX126X_CMD_RESET_STATS              0x00

// Packet Type
#define SX126X_PACKET_TYPE_GFSK             0x00
#define SX126X_PACKET_TYPE_LORA             0x01

// Standby Modes
#define SX126X_STANDBY_RC                   0x00
#define SX126X_STANDBY_XOSC                 0x01

// Regulator Mode
#define SX126X_REGULATOR_LDO                0x00
#define SX126X_REGULATOR_DC_DC              0x01

// LoRa Spreading Factors
#define LORA_SF_5                           0x05
#define LORA_SF_6                           0x06
#define LORA_SF_7                           0x07
#define LORA_SF_8                           0x08
#define LORA_SF_9                           0x09
#define LORA_SF_10                          0x0A
#define LORA_SF_11                          0x0B
#define LORA_SF_12                          0x0C

// LoRa Bandwidth
#define LORA_BW_7_8                         0x00  // 7.81 kHz
#define LORA_BW_10_4                        0x08  // 10.42 kHz
#define LORA_BW_15_6                        0x01  // 15.63 kHz
#define LORA_BW_20_8                        0x09  // 20.83 kHz
#define LORA_BW_31_25                       0x02  // 31.25 kHz
#define LORA_BW_41_7                        0x0A  // 41.67 kHz
#define LORA_BW_62_5                        0x03  // 62.5 kHz
#define LORA_BW_125                         0x04  // 125 kHz
#define LORA_BW_250                         0x05  // 250 kHz
#define LORA_BW_500                         0x06  // 500 kHz

// LoRa Coding Rates
#define LORA_CR_4_5                         0x01
#define LORA_CR_4_6                         0x02
#define LORA_CR_4_7                         0x03
#define LORA_CR_4_8                         0x04

// LoRa Packet Header Types
#define PKT_EXPLICIT_HDR                    0x00
#define PKT_IMPLICIT_HDR                    0x01

// LoRa CRC Types
#define PKT_CRC_OFF                         0x00
#define PKT_CRC_ON                          0x01

// LoRa IQ Setup
#define LORA_IQ_STANDARD                    0x00
#define LORA_IQ_INVERTED                    0x01

// IRQ Masks
#define IRQ_TX_DONE                         0x0001
#define IRQ_RX_DONE                         0x0002
#define IRQ_PREAMBLE_DETECTED               0x0004
#define IRQ_SYNC_WORD_VALID                 0x0008
#define IRQ_HEADER_VALID                    0x0010
#define IRQ_HEADER_ERROR                    0x0020
#define IRQ_CRC_ERROR                       0x0040
#define IRQ_CAD_DONE                        0x0080
#define IRQ_CAD_DETECTED                    0x0100
#define IRQ_TIMEOUT                         0x0200
#define IRQ_ALL                             0x03FF

// RX/TX Fallback Modes
#define SX126X_FALLBACK_STDBY_RC            0x20
#define SX126X_FALLBACK_STDBY_XOSC          0x30
#define SX126X_FALLBACK_FS                  0x40

// PA Configuration
#define SX126X_PA_CONFIG_SX1261             0x01
#define SX126X_PA_CONFIG_SX1262             0x00

// Operating Mode Status (from GET_STATUS)
#define SX126X_MODE_SLEEP                   0x00
#define SX126X_MODE_STDBY_RC                0x20
#define SX126X_MODE_STDBY_XOSC              0x30
#define SX126X_MODE_FS                      0x40
#define SX126X_MODE_RX                      0x50
#define SX126X_MODE_TX                      0x60

#endif // SX126X_DEFS_H
