#ifndef CDP_PACKET_H
#define CDP_PACKET_H

#include <stdint.h>
#include <string.h>

// CDP Packet Constants
#define CDP_SUID_LEN 8
#define CDP_DUID_LEN 8
#define CDP_MUID_LEN 4
#define CDP_HEADER_LEN 27
#define CDP_MAX_PACKET_LEN 255
#define CDP_MAX_DATA_LEN (CDP_MAX_PACKET_LEN - CDP_HEADER_LEN)

// Topic Values
#define CDP_TOPIC_STATUS 0x10
#define CDP_TOPIC_CONTROL 0x7D

// Duck Type Values
#define DUCK_TYPE_PAPA 0x01
#define DUCK_TYPE_MAMA 0x02
#define DUCK_TYPE_DUCKLING 0x03

// Network Constants
#define MAX_HOPS 5
#define BROADCAST_ID "00000000"

// CDP Packet Structure
typedef struct {
    char suid[CDP_SUID_LEN + 1];     // Source Duck ID (8 bytes + null terminator)
    char duid[CDP_DUID_LEN + 1];     // Destination Duck ID (8 bytes + null terminator)
    char muid[CDP_MUID_LEN + 1];     // Message UUID (4 bytes + null terminator)
    uint8_t topic;                    // Message topic/type
    uint8_t duck_type;                // Duck type (Papa/Mama/Duckling)
    uint8_t hop_count;                // Hop count
    uint32_t data_crc;                // Data section CRC
    uint8_t data[CDP_MAX_DATA_LEN];   // Payload data
    uint8_t data_len;                 // Actual data length
} cdp_packet_t;

// Function Prototypes

/**
 * Initialize a CDP packet structure
 * @param packet Pointer to packet structure
 */
void cdp_packet_init(cdp_packet_t* packet);

/**
 * Build a CDP packet into a byte buffer
 * @param packet Pointer to source packet structure
 * @param buffer Output buffer (must be at least CDP_MAX_PACKET_LEN bytes)
 * @param buffer_len Output: total packet length in bytes
 * @return 0 on success, -1 on error
 */
int cdp_packet_build(const cdp_packet_t* packet, uint8_t* buffer, uint8_t* buffer_len);

/**
 * Parse a CDP packet from a byte buffer
 * @param buffer Input buffer containing packet data
 * @param buffer_len Length of buffer
 * @param packet Output: parsed packet structure
 * @return 0 on success, -1 on error
 */
int cdp_packet_parse(const uint8_t* buffer, uint8_t buffer_len, cdp_packet_t* packet);

/**
 * Calculate CRC32 for data section
 * @param data Pointer to data
 * @param len Length of data
 * @return CRC32 value
 */
uint32_t cdp_calculate_crc32(const uint8_t* data, uint8_t len);

/**
 * Generate a random 4-character message UUID
 * @param muid Output buffer (must be at least CDP_MUID_LEN+1 bytes)
 */
void cdp_generate_muid(char* muid);

/**
 * Validate packet IDs (SUID, DUID)
 * @param id Pointer to ID string
 * @param len Length of ID
 * @return 1 if valid, 0 if invalid
 */
int cdp_validate_id(const char* id, uint8_t len);

/**
 * Check if a packet is addressed to this node or is broadcast
 * @param packet Pointer to packet
 * @param my_id This node's ID
 * @return 1 if for this node, 0 otherwise
 */
int cdp_packet_is_for_me(const cdp_packet_t* packet, const char* my_id);

/**
 * Increment hop count in packet
 * @param packet Pointer to packet
 * @return 0 on success, -1 if max hops reached
 */
int cdp_packet_increment_hops(cdp_packet_t* packet);

#endif // CDP_PACKET_H
