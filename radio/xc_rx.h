/* Assembles frames from the RX FIFO. Used by one thread at a time, the one that
 * owns the radio. */
#pragma once

#include "../protocol/xc_protocol.h"

typedef struct {
    XcFrame frame;
    size_t length; /* 0 while waiting for a header */
    size_t received;
    uint32_t started;
} XcRx;

/* Forget a partly received frame. Does not touch the radio. */
void xc_rx_reset(XcRx* rx);
/* One step, call every few ms. True when rx->frame holds a new frame (check
 * crc_ok); it stays valid until the next call. Restarts RX by itself. */
bool xc_rx_poll(XcRx* rx);
