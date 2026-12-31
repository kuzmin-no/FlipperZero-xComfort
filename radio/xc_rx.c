#include "xc_rx.h"
#include "xc_radio.h"

#include <furi.h>

#define XC_TIMEOUT_MARGIN_MS 50

void xc_rx_reset(XcRx* rx) {
    rx->length = 0;
    rx->received = 0;
}

static void xc_rx_restart(XcRx* rx) {
    xc_rx_reset(rx);
    xc_radio_restart_rx();
}

static void xc_rx_read(XcRx* rx, size_t count) {
    uint8_t* target = &rx->frame.data[rx->received];
    xc_radio_read(target, (uint8_t)count);
    xc_bit_transform(target, count);
    rx->received += count;
}

/* The radio is in fixed length mode, so it keeps filling the FIFO after a frame
 * ends. That lets every read but the last leave a byte behind (CC1101 errata:
 * do not empty the FIFO while receiving). For a 255 byte frame the packet ends
 * with it, and the extra bytes are the two appended status bytes, so PKTCTRL1
 * must keep status append on. */
bool xc_rx_poll(XcRx* rx) {
    bool overflow;
    size_t available = xc_radio_rx_count(&overflow);
    if(overflow) {
        xc_rx_restart(rx);
        return false;
    }

    if(rx->length == 0) {
        if(available <= XC_HEADER_LEN) return false;
        xc_rx_read(rx, XC_HEADER_LEN);
        rx->frame.rssi = xc_radio_rssi();
        rx->length = xc_header_length(rx->frame.data);
        if(rx->length == 0) {
            xc_rx_restart(rx);
        } else {
            rx->started = furi_get_tick();
        }
        return false;
    }

    const size_t remaining = rx->length - rx->received;
    if(available > remaining) {
        xc_rx_read(rx, remaining);
        rx->frame.len = (uint8_t)rx->length;
        rx->frame.crc_ok = xc_frame_crc_ok(rx->frame.data, rx->length);
        xc_rx_restart(rx);
        return true;
    }
    if(furi_get_tick() - rx->started > furi_ms_to_ticks(rx->length + XC_TIMEOUT_MARGIN_MS)) {
        xc_rx_restart(rx);
    } else if(available > 1) {
        xc_rx_read(rx, available - 1);
    }
    return false;
}
