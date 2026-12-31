/* Asks whether to keep the capture when leaving the Sniffer. */
#include "../xcomfort_app.h"

static void xc_save_dialog_callback(DialogExResult result, void* context) {
    XcApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, XcEventDialog + result);
}

static void xc_save_to_menu(XcApp* app) {
    scene_manager_search_and_switch_to_previous_scene(app->scene_manager, XcSceneMenu);
}

void xcomfort_scene_save_on_enter(void* context) {
    XcApp* app = context;
    DialogEx* dialog = app->dialog;
    app->saved = false;

    snprintf(
        app->dialog_text,
        sizeof(app->dialog_text),
        "%u packet(s) captured",
        (unsigned)app->history.count);
    dialog_ex_set_header(dialog, "Save data?", 64, 4, AlignCenter, AlignTop);
    dialog_ex_set_text(dialog, app->dialog_text, 64, 32, AlignCenter, AlignCenter);
    dialog_ex_set_left_button_text(dialog, "No");
    dialog_ex_set_right_button_text(dialog, "Yes");
    dialog_ex_set_context(dialog, app);
    dialog_ex_set_result_callback(dialog, xc_save_dialog_callback);
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewDialog);
}

bool xcomfort_scene_save_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;

    if(event.type == SceneManagerEventTypeBack) {
        /* Before an answer Back does nothing, so data is not lost by accident. */
        if(app->saved) xc_save_to_menu(app);
        return true;
    }
    if(event.type != SceneManagerEventTypeCustom) return false;

    if(event.event == XcEventDialog + DialogExResultLeft) {
        xc_save_to_menu(app);
    } else if(event.event == XcEventDialog + DialogExResultCenter) {
        xc_save_to_menu(app);
    } else if(event.event == XcEventDialog + DialogExResultRight) {
        if(app->saved) return true;
        if(xc_capture_save(app->storage, &app->history, app->file_name)) {
            app->saved = true;
            dialog_ex_reset(app->dialog);
            dialog_ex_set_header(app->dialog, "Saved", 64, 4, AlignCenter, AlignTop);
            dialog_ex_set_text(
                app->dialog,
                furi_string_get_cstr(app->file_name),
                64,
                32,
                AlignCenter,
                AlignCenter);
            dialog_ex_set_center_button_text(app->dialog, "OK");
            dialog_ex_set_context(app->dialog, app);
            dialog_ex_set_result_callback(app->dialog, xc_save_dialog_callback);
        } else {
            /* Stays on the question, so the user can retry. */
            dialog_message_show_storage_error(app->dialogs, "Cannot save\nfile");
        }
    } else {
        return false;
    }
    return true;
}

void xcomfort_scene_save_on_exit(void* context) {
    XcApp* app = context;
    dialog_ex_reset(app->dialog);
}
