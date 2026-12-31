/* The "Sniffer" menu item. */
#include "xc_packets.h"

#define TAG "XcSniffer"

/* Worker thread. Send one event at a time, so the worker can never block on a
 * full GUI queue while the GUI thread is waiting for it to stop. */
static void xc_sniff_frame_callback(void* context) {
    XcApp* app = context;
    if(!app->frame_pending) {
        app->frame_pending = true;
        view_dispatcher_send_custom_event(app->view_dispatcher, XcEventFrame);
    }
}

static void xc_sniff_log(const XcFrame* frame) {
    char hex[XC_FRAME_MAX * 3 + 1];
    xc_format_hex(frame->data, frame->len, hex, sizeof(hex));
    FURI_LOG_I(TAG, "%ddBm L%u\n%s", (int)frame->rssi, frame->len, hex);
}

/* Takes queued frames and keeps those with a correct CRC. */
static void xc_sniff_drain(XcApp* app) {
    /* Cleared first: a frame queued during the loop sends a new event. */
    app->frame_pending = false;
    XcFrame frame;
    bool added = false;
    bool moved = false;
    /* Bounded, so a busy channel cannot keep Back from being handled. */
    for(int i = 0; i < 8 && xc_worker_take(app->worker, &frame); i++) {
        if(!frame.crc_ok) continue;
        xc_sniff_log(&frame);
        if(xc_history_add(&app->history, &frame)) moved = true;
        added = true;
    }
    if(added) {
        xc_packets_refresh(app, NULL, moved);
        notification_message(app->notifications, &sequence_blink_blue_10);
    }
}

/* The radio is open only while capturing or sending, and is set up from scratch
 * each time, so a replugged module is configured again. */
static bool xc_sniff_start(XcApp* app) {
    const XcModule module = app->settings.module;
    if(!xc_radio_start(module, xc_settings_frequency(&app->settings, module))) return false;
    app->capturing = true;
    xc_worker_start(app->worker, xc_sniff_frame_callback, app);
    return true;
}

static void xc_sniff_stop(XcApp* app) {
    xc_worker_stop(app->worker);
    xc_sniff_drain(app); /* keep frames that are still queued */
    xc_radio_stop();
    app->capturing = false;
}

void xcomfort_scene_sniff_on_enter(void* context) {
    XcApp* app = context;
    xc_history_reset(&app->history);
    app->frame_pending = false;
    app->capturing = false;
    app->browsing = false;

    notification_message(app->notifications, &sequence_display_backlight_enforce_on);
    const bool started = xc_sniff_start(app);
    xc_packets_refresh(app, started ? NULL : xc_packets_radio_error(app), true);
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewSniff);
}

bool xcomfort_scene_sniff_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;

    if(event.type == SceneManagerEventTypeBack) {
        if(app->capturing) xc_sniff_stop(app);
        if(!app->history.count) return false; /* nothing to save */
        scene_manager_next_scene(app->scene_manager, XcSceneSave);
        return true;
    }
    if(event.type != SceneManagerEventTypeCustom) return false;

    switch(event.event) {
    case XcEventFrame:
        xc_sniff_drain(app);
        if(app->capturing && xc_worker_lost(app->worker)) {
            xc_sniff_stop(app);
            xc_packets_refresh(app, "Module disconnected", false);
        }
        return true;
    case XcEventToggle: {
        const char* error = NULL;
        if(app->capturing) {
            xc_sniff_stop(app);
        } else if(!xc_sniff_start(app)) {
            error = xc_packets_radio_error(app);
        }
        xc_packets_refresh(app, error, false);
        return true;
    }
    default:
        return xc_packets_on_event(app, event.event);
    }
}

void xcomfort_scene_sniff_on_exit(void* context) {
    XcApp* app = context;
    if(app->capturing) {
        xc_worker_stop(app->worker);
        app->capturing = false;
    }
    xc_radio_stop(); /* no-op if already stopped */
    notification_message(app->notifications, &sequence_display_backlight_enforce_auto);
}
