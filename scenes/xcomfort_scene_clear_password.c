/* Confirms before running XcActionClearPassword. */
#include "../xcomfort_app.h"

static void xc_clear_password_dialog_callback(DialogExResult result, void* context) {
    XcApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, XcEventDialog + result);
}

void xcomfort_scene_clear_password_on_enter(void* context) {
    XcApp* app = context;
    const XcDevice* device = xc_discovery_device(app->discovery, app->device_index);
    furi_check(device);

    snprintf(app->dialog_text, sizeof(app->dialog_text), "SN %lu", device->serial);
    dialog_ex_set_header(app->dialog, "Clear password?", 64, 4, AlignCenter, AlignTop);
    dialog_ex_set_text(app->dialog, app->dialog_text, 64, 32, AlignCenter, AlignCenter);
    dialog_ex_set_left_button_text(app->dialog, "No");
    dialog_ex_set_right_button_text(app->dialog, "Yes");
    dialog_ex_set_context(app->dialog, app);
    dialog_ex_set_result_callback(app->dialog, xc_clear_password_dialog_callback);
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewDialog);
}

bool xcomfort_scene_clear_password_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;
    if(event.type != SceneManagerEventTypeCustom) return false;

    if(event.event == XcEventDialog + DialogExResultRight) {
        app->pending_action = XcActionClearPassword;
        scene_manager_next_scene(app->scene_manager, XcSceneAction);
    } else if(
        event.event == XcEventDialog + DialogExResultLeft ||
        event.event == XcEventDialog + DialogExResultCenter) {
        scene_manager_previous_scene(app->scene_manager);
    } else {
        return false;
    }
    return true;
}

void xcomfort_scene_clear_password_on_exit(void* context) {
    XcApp* app = context;
    dialog_ex_reset(app->dialog);
}
