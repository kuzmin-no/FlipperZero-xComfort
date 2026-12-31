/* xComfort frame handling. Plain C, no Furi code, callable from any thread. */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define XC_HEADER_LEN 3u
#define XC_FRAME_MIN  0x12u
#define XC_FRAME_MAX  255u

typedef struct {
    uint8_t data[XC_FRAME_MAX]; /* after bit transform */
    uint8_t len;
    bool crc_ok;
    float rssi; /* dBm */
} XcFrame;

/* Inverts and bit-reverses each byte, in place. The same call converts both
 * from on-air to protocol bytes and back. */
void xc_bit_transform(uint8_t* data, size_t len);

uint16_t xc_crc16_kermit(const uint8_t* data, size_t len);

/* Takes XC_HEADER_LEN transformed bytes. Returns the frame length, or 0 to reject. */
size_t xc_header_length(const uint8_t* header);

/* Checks the CRC stored low byte first in the last two bytes. */
bool xc_frame_crc_ok(const uint8_t* data, size_t len);

/* Writes "AA BB ..", 6 bytes per line, each line ending in '\n'. Output is
 * always terminated and cut at a whole byte. Returns the characters written. */
size_t xc_format_hex(const uint8_t* data, size_t len, char* out, size_t out_size);
