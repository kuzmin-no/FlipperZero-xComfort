#include "xc_packet.h"

#include <string.h>

#define XC_HEADER_SIZE 16u
#define XC_ACK_SIZE    18u

static void xc_put_le32(uint8_t* out, uint32_t value) {
    for(int i = 0; i < 4; i++) out[i] = (uint8_t)(value >> (8 * i));
}

static uint32_t xc_get_le32(const uint8_t* in) {
    return (uint32_t)in[0] | ((uint32_t)in[1] << 8) | ((uint32_t)in[2] << 16) |
           ((uint32_t)in[3] << 24);
}

size_t xc_packet_build(
    uint8_t* out,
    uint8_t message_type,
    uint8_t class_flags,
    uint8_t number,
    uint32_t destination,
    uint8_t data_type,
    const uint8_t* data,
    size_t data_len) {
    const size_t total = XC_HEADER_SIZE + 1 + data_len + 2;
    if(total > XC_FRAME_MAX) return 0;

    out[0] = message_type;
    out[1] = 0x00;
    out[2] = (uint8_t)total;
    out[3] = (uint8_t)(0x10 | (number & 0x0F)); /* type 1: direct */
    out[4] = class_flags;
    out[5] = 0x07; /* mains powered */
    out[6] = 0; /* source channel */
    xc_put_le32(&out[7], XC_OWN_SERIAL);
    out[11] = 0; /* destination channel */
    xc_put_le32(&out[12], destination);
    out[16] = data_type;
    if(data_len) memcpy(&out[17], data, data_len);

    const uint16_t crc = xc_crc16_kermit(out, total - 2);
    out[total - 2] = (uint8_t)crc;
    out[total - 1] = (uint8_t)(crc >> 8);
    return total;
}

bool xc_packet_parse(const uint8_t* frame, size_t len, XcPacket* packet) {
    if(len < XC_ACK_SIZE || len > XC_FRAME_MAX || frame[2] != len) return false;
    if(!xc_frame_crc_ok(frame, len)) return false;
    if(len == XC_ACK_SIZE && frame[0] != XC_MSG_ACK) return false;

    packet->message_type = frame[0];
    packet->telegram = frame[3];
    packet->class_flags = frame[4];
    packet->battery = frame[5];
    packet->source = xc_get_le32(&frame[7]);
    packet->destination = xc_get_le32(&frame[12]);
    packet->has_data_type = len > XC_ACK_SIZE;
    packet->data_type = packet->has_data_type ? frame[16] : XC_DATA_NONE;
    packet->data = packet->has_data_type ? &frame[17] : NULL;
    packet->data_len = packet->has_data_type ? len - XC_HEADER_SIZE - 3 : 0;
    return true;
}

const uint8_t* xc_packet_memory(const XcPacket* packet, uint16_t address, uint8_t length) {
    /* 00, address (2), count, bytes */
    if(!packet->has_data_type || packet->data_type != XC_DATA_MEMORY) return NULL;
    if(packet->data_len < 4u + length) return NULL;
    if((uint16_t)(packet->data[1] | (packet->data[2] << 8)) != address) return NULL;
    if(packet->data[3] < length || packet->data[3] > packet->data_len - 4) return NULL;
    return &packet->data[4];
}

const uint8_t*
    xc_packet_memory_partial(const XcPacket* packet, uint16_t address, uint8_t max_length, uint8_t* out_count) {
    /* 00, address (2), count, bytes. Unlike xc_packet_memory, the device may
     * answer with fewer bytes than requested (max_length), never more.
     *
     * Some devices echo back the REQUESTED length in the count byte
     * (data[3]) even when they only actually send fewer bytes - e.g. they
     * answer a 16-byte request with just 8 bytes of data but still report
     * count=16. So the actual byte count is taken from the frame's real
     * length (data_len, already CRC-verified by xc_packet_parse), not from
     * the device's own count field. */
    if(!packet->has_data_type || packet->data_type != XC_DATA_MEMORY) return NULL;
    if(packet->data_len < 4u) return NULL;
    if((uint16_t)(packet->data[1] | (packet->data[2] << 8)) != address) return NULL;
    size_t available = packet->data_len - 4u;
    if(available == 0) return NULL;
    if(available > max_length) available = max_length;
    *out_count = (uint8_t)available;
    return &packet->data[4];
}
