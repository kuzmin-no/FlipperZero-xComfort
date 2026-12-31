#include "xc_protocol.h"

void xc_bit_transform(uint8_t* data, size_t len) {
    if(data == NULL) {
        return;
    }

    for(size_t i = 0; i < len; i++) {
        unsigned char b = data[i];
        b = ~b;

        // Swap adjacent bits, then pairs, then nibbles
        b = ((b & 0xAA) >> 1) | ((b & 0x55) << 1);
        b = ((b & 0xCC) >> 2) | ((b & 0x33) << 2);
        b = ((b & 0xF0) >> 4) | ((b & 0x0F) << 4);

        data[i] = b;
    }
}

uint16_t xc_crc16_kermit(const uint8_t* data, size_t len) {
    uint16_t crc = 0;
    for(size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for(int bit = 0; bit < 8; bit++) {
            crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0x8408) : (uint16_t)(crc >> 1);
        }
    }
    return crc;
}

size_t xc_header_length(const uint8_t* header) {
    if(header[1] != 0x00) return 0;
    if(header[2] < XC_FRAME_MIN) return 0;
    return header[2];
}

bool xc_frame_crc_ok(const uint8_t* data, size_t len) {
    if(len < 3) return false;
    uint16_t stored = (uint16_t)(data[len - 2] | (data[len - 1] << 8));
    return xc_crc16_kermit(data, len - 2) == stored;
}

size_t xc_format_hex(const uint8_t* data, size_t len, char* out, size_t out_size) {
    static const char digits[] = "0123456789ABCDEF";
    size_t pos = 0;
    if(out_size == 0) return 0;
    for(size_t i = 0; i < len; i++) {
        /* two digits, one separator, one terminator */
        if(pos + 4 > out_size) break;
        out[pos++] = digits[data[i] >> 4];
        out[pos++] = digits[data[i] & 0x0F];
        out[pos++] = (i % 6 == 5 || i + 1 == len) ? '\n' : ' ';
    }
    out[pos] = '\0';
    return pos;
}
