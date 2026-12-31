/* The last captured or loaded packets, oldest first. GUI thread only. */
#pragma once

#include "protocol/xc_protocol.h"

#define XC_HISTORY_FRAMES 50

typedef struct {
    XcFrame frames[XC_HISTORY_FRAMES]; /* ring buffer */
    size_t start;
    size_t count;
    size_t index; /* shown packet, 0 is the oldest */
} XcHistory;

void xc_history_reset(XcHistory* history);
/* position 0 is the oldest; returns NULL if out of range. */
const XcFrame* xc_history_get(const XcHistory* history, size_t position);
/* Drops the oldest packet when full. The shown packet follows new ones only
 * while the newest is shown. Returns true if the shown packet changed. */
bool xc_history_add(XcHistory* history, const XcFrame* frame);
