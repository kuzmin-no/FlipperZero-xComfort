/* Runs one XcAction on the current device (app->pending_action) and shows the
 * result. Dump EEPROM additionally shows progress. */
#include "../xcomfort_app.h"

static const char* xc_action_title(XcAction action) {
    switch(action) {
    case XcActionOn:
        return "Switching on...";
    case XcActionOff:
        return "Switching off...";
    case XcActionClearPassword:
        return "Clearing password...";
    case XcActionDumpEeprom:
        return "Dumping EEPROM...";
    case XcActionDetails:
        return "Reading details...";
    }
    return "Working...";
}

static void xc_action_callback(void* context) {
    XcApp* app = context;
    if(!app->discovery_pending) {
        app->discovery_pending = true;
        view_dispatcher_send_custom_event(app->view_dispatcher, XcEventDiscovery);
    }
}

/* Clear password is reached via an extra confirmation scene
 * (XcSceneClearPassword); leaving Action the normal way (one scene back)
 * would land back on that dialog and ask again. Skip straight to More
 * instead. Every other action is pushed directly from More, so a plain
 * scene_manager_previous_scene is correct for them. */
static void xc_action_leave(XcApp* app) {
    if(app->pending_action == XcActionClearPassword) {
        scene_manager_search_and_switch_to_previous_scene(app->scene_manager, XcSceneMore);
    } else {
        scene_manager_previous_scene(app->scene_manager);
    }
}

static void xc_action_button_callback(GuiButtonType result, InputType type, void* context) {
    XcApp* app = context;
    if(result == GuiButtonTypeCenter && type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->view_dispatcher, XcEventRetry);
    }
}

static void xc_action_show(XcApp* app, const char* title, const char* detail, bool retry) {
    widget_reset(app->widget);
    widget_add_string_element(
        app->widget, 64, 16, AlignCenter, AlignCenter, FontPrimary, title);
    widget_add_string_element(
        app->widget, 64, 34, AlignCenter, AlignCenter, FontSecondary, detail);
    if(retry) {
        widget_add_button_element(
            app->widget, GuiButtonTypeCenter, "OK", xc_action_button_callback, app);
    }
}

/* XcActionDetails result: the two text fields read from EEPROM. */
static void xc_action_show_details(XcApp* app) {
    widget_reset(app->widget);
    char text[96];
    snprintf(
        text,
        sizeof(text),
        "Description:\n%s\n\nProduct/date:\n%s",
        xc_discovery_details_description(app->discovery),
        xc_discovery_details_product(app->discovery));
    widget_add_text_box_element(app->widget, 0, 0, 128, 54, AlignLeft, AlignTop, text, false);
    widget_add_button_element(
        app->widget, GuiButtonTypeCenter, "OK", xc_action_button_callback, app);
}

static void xc_action_start(XcApp* app) {
    const XcDevice* device = xc_discovery_device(app->discovery, app->device_index);
    furi_check(device);
    const XcModule module = app->settings.module;
    xc_action_show(app, xc_action_title(app->pending_action), "", false);
    xc_discovery_start_action(
        app->discovery,
        module,
        xc_settings_frequency(&app->settings, module),
        device->serial,
        app->pending_action,
        app->file_name,
        xc_action_callback,
        app);
}

static void xc_action_update(XcApp* app) {
    app->discovery_pending = false;
    const XcDiscoveryState state = xc_discovery_state(app->discovery);

    if(state == XcDiscoveryRunning) {
        if(app->pending_action == XcActionDumpEeprom) {
            snprintf(
                app->dialog_text,
                sizeof(app->dialog_text),
                "%lu / %u bytes",
                xc_discovery_progress(app->discovery),
                XC_EEPROM_SIZE);
            xc_action_show(app, xc_action_title(app->pending_action), app->dialog_text, false);
        }
        return;
    }

    xc_discovery_stop(app->discovery);
    const char* detail = "";
    switch(state) {
    case XcActionOk:
        notification_message(app->notifications, &sequence_blink_green_100);
        if(app->pending_action == XcActionDetails) {
            xc_action_show_details(app);
        } else {
            if(app->pending_action == XcActionDumpEeprom) {
                snprintf(
                    app->dialog_text,
                    sizeof(app->dialog_text),
                    "Saved as %s",
                    furi_string_get_cstr(app->file_name));
                detail = app->dialog_text;
            }
            xc_action_show(app, "Done", detail, true);
        }
        break;
    case XcActionNoReply:
        notification_message(app->notifications, &sequence_blink_red_100);
        xc_action_show(app, "No reply from device", "Device out of range?", true);
        break;
    case XcActionStorageError:
        notification_message(app->notifications, &sequence_blink_red_100);
        xc_action_show(app, "Storage error", "Check the SD card", true);
        break;
    case XcDiscoveryTxBlocked:
        notification_message(app->notifications, &sequence_blink_red_100);
        xc_action_show(app, "Failed", "TX blocked by region", true);
        break;
    case XcDiscoveryModuleLost:
        notification_message(app->notifications, &sequence_blink_red_100);
        xc_action_show(app, "Failed", "Module disconnected", true);
        break;
    default:
        notification_message(app->notifications, &sequence_blink_red_100);
        xc_action_show(
            app,
            "Failed",
            app->settings.module == XcModuleExternal ? "No external module" : "Radio error",
            true);
        break;
    }
}

void xcomfort_scene_action_on_enter(void* context) {
    XcApp* app = context;
    app->discovery_pending = false;
    xc_action_start(app);
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewWidget);
}

bool xcomfort_scene_action_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;
    if(event.type == SceneManagerEventTypeBack) {
        xc_action_leave(app);
        return true;
    }
    if(event.type != SceneManagerEventTypeCustom) return false;

    if(event.event == XcEventDiscovery) {
        xc_action_update(app);
    } else if(event.event == XcEventRetry) {
        /* also used as "OK" to leave the result screen */
        if(xc_discovery_state(app->discovery) == XcDiscoveryRunning) return true;
        xc_action_leave(app);
    } else {
        return false;
    }
    return true;
}

void xcomfort_scene_action_on_exit(void* context) {
    XcApp* app = context;
    xc_discovery_stop(app->discovery); /* Back while running cancels it */
    widget_reset(app->widget);
}
