/* Shared by the Sniffer and Saved scenes: showing, browsing and sending the
 * packets in app->history. */
#pragma once

#include "../xcomfort_app.h"

void xc_packets_refresh(XcApp* app, const char* status, bool reset_scroll);
const char* xc_packets_radio_error(const XcApp* app);
/* Handles Prev, Next and Send. Sending is ignored while capturing. */
bool xc_packets_on_event(XcApp* app, uint32_t event);
