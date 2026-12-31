/* xComfort packet encoding and decoding (RF protocol specification).
 * Plain C, no Furi code. */
#pragma once

#include "xc_protocol.h"

#define XC_MSG_ACK        0x01
#define XC_MSG_ALLIVE     0x11
#define XC_MSG_SELECT     0x13
#define XC_MSG_GET_EEPROM 0x30
#define XC_MSG_SET_EEPROM 0x31
#define XC_MSG_ON         0x50
#define XC_MSG_OFF        0x51

#define XC_CLASS_REQUEST 0x81 /* engineering tool + request */
#define XC_CLASS_CONFIRM 0x82 /* engineering tool + confirm */
#define XC_CLASS_ANSWER  0xA0
#define XC_CLASS_MASK    0xE0

#define XC_DATA_NONE          0x00
#define XC_DATA_MEMORY        0x06
#define XC_DATA_MEMORY_REQ    0x07
#define XC_DATA_ALLIVE_FILTER 0x0C

#define XC_SCAN_ALL      0x03 /* start a new scan */
#define XC_SCAN_UNMARKED 0x02 /* only devices not yet selected */

/* Our address, as used by the configuration interface. */
#define XC_OWN_SERIAL 0x00000080UL

#define XC_INFO_ADDRESS 0x0008
#define XC_INFO_LENGTH  8

typedef struct {
    uint8_t message_type;
    uint8_t telegram; /* type and number */
    uint8_t class_flags;
    uint8_t battery;
    uint32_t source;
    uint32_t destination;
    bool has_data_type; /* false for an 18 byte ACK */
    uint8_t data_type;
    const uint8_t* data; /* data section, inside the parsed buffer */
    size_t data_len;
} XcPacket;

/* Builds a direct packet from our address, CRC included. out must hold
 * XC_FRAME_MAX bytes. Returns the length, or 0 if the data does not fit. */
size_t xc_packet_build(
    uint8_t* out,
    uint8_t message_type,
    uint8_t class_flags,
    uint8_t number,
    uint32_t destination,
    uint8_t data_type,
    const uint8_t* data,
    size_t data_len);

/* False if the length or CRC is wrong. */
bool xc_packet_parse(const uint8_t* frame, size_t len, XcPacket* packet);

/* For a MEMORY data section: returns the bytes read from address, or NULL if
 * the packet is not a matching EEPROM reply of at least length bytes. */
const uint8_t* xc_packet_memory(const XcPacket* packet, uint16_t address, uint8_t length);

/* Like xc_packet_memory, but accepts a reply shorter than requested: some
 * devices answer a 16-byte EEPROM read with only 8 bytes. max_length is what
 * was requested; *out_count is set to what the device actually sent
 * (1..max_length). NULL if the packet does not match or decode. */
const uint8_t*
    xc_packet_memory_partial(const XcPacket* packet, uint16_t address, uint8_t max_length, uint8_t* out_count);
