#include "xc_packets.h"

#define TAG "XcPackets"

void xc_packets_refresh(XcApp* app, const char* status, bool reset_scroll) {
    XcViewMode mode = XcViewModeStopped;
    if(app->browsing) {
        mode = XcViewModeSaved;
    } else if(app->capturing) {
        mode = XcViewModeRx;
    }
    xc_sniff_view_update(
        app->sniff_view,
        xc_history_get(&app->history, app->history.index),
        app->history.index,
        app->history.count,
        mode,
        xc_settings_frequency(&app->settings, app->settings.module),
        status,
        reset_scroll);
}

const char* xc_packets_radio_error(const XcApp* app) {
    return app->settings.module == XcModuleExternal ? "No external module" : "Radio error";
}

/* Not capturing, so the worker is stopped and the GUI thread owns the radio. */
static void xc_packets_send(XcApp* app) {
    const XcFrame* frame = xc_history_get(&app->history, app->history.index);
    if(!frame) return;

    xc_packets_refresh(app, "Sending...", false);
    notification_message(app->notifications, &sequence_blink_magenta_10);

    const XcModule module = app->settings.module;
    if(!xc_radio_start(module, xc_settings_frequency(&app->settings, module))) {
        xc_packets_refresh(app, xc_packets_radio_error(app), false);
        return;
    }
    XcTxResult result = xc_radio_send(frame->data, frame->len);
    xc_radio_stop();
    FURI_LOG_I(TAG, "TX L%u result %d", frame->len, result);

    const char* status = "Sent";
    if(result == XcTxNotAllowed) status = "TX blocked by region";
    if(result == XcTxFailed) status = "TX failed";
    xc_packets_refresh(app, status, false);
}

bool xc_packets_on_event(XcApp* app, uint32_t event) {
    switch(event) {
    case XcEventSend:
        if(!app->capturing) xc_packets_send(app);
        return true;
    case XcEventPrev:
        if(app->history.index > 0) {
            app->history.index--;
            xc_packets_refresh(app, NULL, true);
        }
        return true;
    case XcEventNext:
        if(app->history.index + 1 < app->history.count) {
            app->history.index++;
            xc_packets_refresh(app, NULL, true);
        }
        return true;
    default:
        return false;
    }
}
