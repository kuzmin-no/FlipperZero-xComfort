/* "Discover": runs the scan and shows progress. */
#include "../xcomfort_app.h"

/* Discovery thread. One event at a time, see the Sniffer callback. */
static void xc_scan_callback(void* context) {
    XcApp* app = context;
    if(!app->discovery_pending) {
        app->discovery_pending = true;
        view_dispatcher_send_custom_event(app->view_dispatcher, XcEventDiscovery);
    }
}

static void xc_scan_button_callback(GuiButtonType result, InputType type, void* context) {
    XcApp* app = context;
    if(result == GuiButtonTypeCenter && type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, XcEventRetry);
    }
}

static void xc_scan_show(XcApp* app, const char* title, const char* detail, bool retry) {
    widget_reset(app->widget);
    widget_add_string_element(
        app->widget, 64, 16, AlignCenter, AlignCenter, FontPrimary, title);
    widget_add_string_element(
        app->widget, 64, 34, AlignCenter, AlignCenter, FontSecondary, detail);
    if(retry) {
        widget_add_button_element(
            app->widget, GuiButtonTypeCenter, "Retry", xc_scan_button_callback, app);
    }
}

static void xc_scan_start(XcApp* app) {
    app->device_index = 0;
    app->discovery_pending = false;
    xc_scan_show(app, "Discovering...", "Found: 0", false);
    const XcModule module = app->settings.module;
    xc_discovery_start(
        app->discovery,
        module,
        xc_settings_frequency(&app->settings, module),
        xc_scan_callback,
        app);
}

static const char* xc_scan_error(const XcApp* app, XcDiscoveryState state) {
    if(state == XcDiscoveryTxBlocked) return "TX blocked by region";
    if(state == XcDiscoveryModuleLost) return "Module disconnected";
    if(state == XcDiscoveryRadioError) {
        return app->settings.module == XcModuleExternal ? "No external module" : "Radio error";
    }
    return "Press Retry to scan again";
}

static void xc_scan_update(XcApp* app) {
    app->discovery_pending = false;
    const XcDiscoveryState state = xc_discovery_state(app->discovery);
    const size_t count = xc_discovery_count(app->discovery);

    if(state == XcDiscoveryRunning) {
        snprintf(app->dialog_text, sizeof(app->dialog_text), "Found: %u", (unsigned)count);
        xc_scan_show(app, "Discovering...", app->dialog_text, false);
        return;
    }

    xc_discovery_stop(app->discovery);
    notification_message(app->notifications, &sequence_blink_blue_100);
    if(count) {
        /* Also after an error, so what was found is not lost. */
        scene_manager_next_scene(app->scene_manager, XcSceneDevices);
    } else {
        xc_scan_show(app, "No devices found", xc_scan_error(app, state), true);
    }
}

void xcomfort_scene_scan_on_enter(void* context) {
    XcApp* app = context;
    xc_scan_start(app);
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewWidget);
}

bool xcomfort_scene_scan_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;
    if(event.type != SceneManagerEventTypeCustom) return false;

    if(event.event == XcEventDiscovery) {
        xc_scan_update(app);
    } else if(event.event == XcEventRetry) {
        xc_discovery_stop(app->discovery);
        xc_scan_start(app);
    } else {
        return false;
    }
    return true;
}

void xcomfort_scene_scan_on_exit(void* context) {
    XcApp* app = context;
    xc_discovery_stop(app->discovery); /* Back during a scan cancels it */
    widget_reset(app->widget);
}
