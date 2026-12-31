#include "xcomfort_app.h"

static bool xc_custom_event_callback(void* context, uint32_t event) {
    XcApp* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool xc_navigation_event_callback(void* context) {
    XcApp* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

static XcApp* xc_app_alloc(void) {
    XcApp* app = malloc(sizeof(XcApp));
    app->gui = furi_record_open(RECORD_GUI);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);
    app->storage = furi_record_open(RECORD_STORAGE);
    app->dialogs = furi_record_open(RECORD_DIALOGS);
    app->view_dispatcher = view_dispatcher_alloc();
    app->scene_manager = scene_manager_alloc(&xcomfort_scene_handlers, app);

    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(app->view_dispatcher, xc_custom_event_callback);
    view_dispatcher_set_navigation_event_callback(
        app->view_dispatcher, xc_navigation_event_callback);

    app->submenu = submenu_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, XcViewSubmenu, submenu_get_view(app->submenu));
    app->sniff_view = xc_sniff_view_alloc(app->view_dispatcher);
    view_dispatcher_add_view(
        app->view_dispatcher, XcViewSniff, xc_sniff_view_get_view(app->sniff_view));
    app->widget = widget_alloc();
    view_dispatcher_add_view(app->view_dispatcher, XcViewWidget, widget_get_view(app->widget));
    app->settings_list = variable_item_list_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher,
        XcViewSettings,
        variable_item_list_get_view(app->settings_list));
    app->dialog = dialog_ex_alloc();
    view_dispatcher_add_view(app->view_dispatcher, XcViewDialog, dialog_ex_get_view(app->dialog));

    app->device_view = xc_device_view_alloc(app->view_dispatcher);
    view_dispatcher_add_view(
        app->view_dispatcher, XcViewDevice, xc_device_view_get_view(app->device_view));
    app->calib_view = xc_calib_view_alloc(app->view_dispatcher);
    view_dispatcher_add_view(
        app->view_dispatcher, XcViewCalibration, xc_calib_view_get_view(app->calib_view));

    xc_settings_load(&app->settings);
    xc_radio_init();
    app->worker = xc_worker_alloc();
    app->discovery = xc_discovery_alloc(app->storage);
    app->calib_tx = xc_calib_tx_alloc();
    app->file_name = furi_string_alloc();

    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    return app;
}

static void xc_app_free(XcApp* app) {
    furi_string_free(app->file_name);
    xc_calib_tx_free(app->calib_tx);
    xc_discovery_free(app->discovery);
    xc_worker_free(app->worker);
    xc_radio_deinit();

    view_dispatcher_remove_view(app->view_dispatcher, XcViewCalibration);
    xc_calib_view_free(app->calib_view);
    view_dispatcher_remove_view(app->view_dispatcher, XcViewDevice);
    xc_device_view_free(app->device_view);
    view_dispatcher_remove_view(app->view_dispatcher, XcViewDialog);
    dialog_ex_free(app->dialog);
    view_dispatcher_remove_view(app->view_dispatcher, XcViewSettings);
    variable_item_list_free(app->settings_list);
    view_dispatcher_remove_view(app->view_dispatcher, XcViewWidget);
    widget_free(app->widget);
    view_dispatcher_remove_view(app->view_dispatcher, XcViewSniff);
    xc_sniff_view_free(app->sniff_view);
    view_dispatcher_remove_view(app->view_dispatcher, XcViewSubmenu);
    submenu_free(app->submenu);

    scene_manager_free(app->scene_manager);
    view_dispatcher_free(app->view_dispatcher);
    furi_record_close(RECORD_DIALOGS);
    furi_record_close(RECORD_STORAGE);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_GUI);
    free(app);
}

int32_t xcomfort_app(void* p) {
    UNUSED(p);
    XcApp* app = xc_app_alloc();
    scene_manager_next_scene(app->scene_manager, XcSceneMenu);
    view_dispatcher_run(app->view_dispatcher);
    /* Runs on_exit of the active scene if one is left. */
    scene_manager_stop(app->scene_manager);
    xc_app_free(app);
    return 0;
}
