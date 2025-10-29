#ifndef COMMON_UTILS_H
#define COMMON_UTILS_H

#include <stdint.h>
#include <stdio.h>
#include "cdp_packet.h"
#include "sx126x.h"

// Debug output macros
#define DEBUG_PRINT(fmt, ...) printf("[DEBUG] " fmt "\n", ##__VA_ARGS__)
#define INFO_PRINT(fmt, ...) printf("[INFO] " fmt "\n", ##__VA_ARGS__)
#define ERROR_PRINT(fmt, ...) printf("[ERROR] " fmt "\n", ##__VA_ARGS__)

/**
 * Print CDP packet information
 * @param packet Pointer to packet
 */
static inline void print_packet_info(const cdp_packet_t* packet) {
    printf("  SUID: %s\n", packet->suid);
    printf("  DUID: %s\n", packet->duid);
    printf("  MUID: %s\n", packet->muid);
    printf("  Topic: 0x%02X\n", packet->topic);
    printf("  Type: 0x%02X ", packet->duck_type);

    switch (packet->duck_type) {
        case DUCK_TYPE_PAPA:
            printf("(Papa)\n");
            break;
        case DUCK_TYPE_MAMA:
            printf("(Mama)\n");
            break;
        case DUCK_TYPE_DUCKLING:
            printf("(Duckling)\n");
            break;
        default:
            printf("(Unknown)\n");
            break;
    }

    printf("  Hops: %d\n", packet->hop_count);
    printf("  Data Len: %d\n", packet->data_len);

    if (packet->data_len > 0) {
        printf("  Data: ");
        for (int i = 0; i < packet->data_len && i < 32; i++) {
            if (packet->data[i] >= 0x20 && packet->data[i] <= 0x7E) {
                printf("%c", packet->data[i]);
            } else {
                printf(".");
            }
        }
        if (packet->data_len > 32) {
            printf("...");
        }
        printf("\n");
    }
}

/**
 * Print packet status information (RSSI, SNR)
 * @param status Pointer to packet status
 */
static inline void print_packet_status(const sx126x_packet_status_t* status) {
    printf("  RSSI: %d dBm, SNR: %d dB\n", status->rssi, status->snr);
}

/**
 * Get milliseconds since boot
 * @return Milliseconds since boot
 */
static inline uint32_t get_time_ms(void) {
    return to_ms_since_boot(get_absolute_time());
}

/**
 * Generate a simple random number (using time-based seed)
 * Note: Not cryptographically secure
 * @return Random 32-bit value
 */
static inline uint32_t simple_rand(void) {
    static uint32_t seed = 0;
    if (seed == 0) {
        seed = get_time_ms();
    }
    seed = seed * 1103515245 + 12345;
    return seed;
}

/**
 * Create a status/telemetry packet
 * @param packet Output packet
 * @param my_id This node's ID
 * @param dest_id Destination ID (or BROADCAST_ID)
 * @param duck_type This node's type
 * @param data Data string
 * @param data_len Length of data
 */
static inline void create_status_packet(cdp_packet_t* packet, const char* my_id,
                                       const char* dest_id, uint8_t duck_type,
                                       const uint8_t* data, uint8_t data_len) {
    cdp_packet_init(packet);

    strncpy(packet->suid, my_id, CDP_SUID_LEN);
    strncpy(packet->duid, dest_id, CDP_DUID_LEN);
    cdp_generate_muid(packet->muid);

    packet->topic = CDP_TOPIC_STATUS;
    packet->duck_type = duck_type;
    packet->hop_count = 0;

    if (data != NULL && data_len > 0) {
        packet->data_len = (data_len > CDP_MAX_DATA_LEN) ? CDP_MAX_DATA_LEN : data_len;
        memcpy(packet->data, data, packet->data_len);
    }
}

#endif // COMMON_UTILS_H
