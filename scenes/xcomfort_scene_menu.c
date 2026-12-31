#include "../xcomfort_app.h"

typedef enum {
    XcMenuDiscover,
    XcMenuSniffer,
    XcMenuSaved,
    XcMenuRadioSettings,
    XcMenuExit,
} XcMenuItem;

static void xc_menu_callback(void* context, uint32_t index) {
    XcApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

/* Lets the user pick a capture file and loads it. False if cancelled or the
 * file could not be read. */
static bool xc_menu_open_capture(XcApp* app) {
    xc_capture_make_dir(app->storage);

    DialogsFileBrowserOptions options;
    dialog_file_browser_set_basic_options(&options, XC_CAPTURE_EXTENSION, NULL);
    options.base_path = XC_CAPTURE_DIR;
    options.hide_ext = true;

    FuriString* path = furi_string_alloc_set_str(XC_CAPTURE_DIR);
    bool loaded = false;
    if(dialog_file_browser_show(app->dialogs, path, path, &options)) {
        loaded = xc_capture_load(app->storage, furi_string_get_cstr(path), &app->history);
        if(!loaded) {
            dialog_message_show_storage_error(app->dialogs, "Cannot load\nfile");
        }
    }
    furi_string_free(path);
    return loaded;
}

void xcomfort_scene_menu_on_enter(void* context) {
    XcApp* app = context;
    Submenu* menu = app->submenu;
    submenu_set_header(menu, "xComfort");
    submenu_add_item(menu, "Discover", XcMenuDiscover, xc_menu_callback, app);
    submenu_add_item(menu, "Sniffer", XcMenuSniffer, xc_menu_callback, app);
    submenu_add_item(menu, "Saved", XcMenuSaved, xc_menu_callback, app);
    submenu_add_item(menu, "Radio Settings", XcMenuRadioSettings, xc_menu_callback, app);
    submenu_add_item(menu, "Exit", XcMenuExit, xc_menu_callback, app);
    submenu_set_selected_item(
        menu, scene_manager_get_scene_state(app->scene_manager, XcSceneMenu));
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewSubmenu);
}

bool xcomfort_scene_menu_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;
    if(event.type != SceneManagerEventTypeCustom || event.event > XcMenuExit) return false;

    scene_manager_set_scene_state(app->scene_manager, XcSceneMenu, event.event);
    switch(event.event) {
    case XcMenuSniffer:
        scene_manager_next_scene(app->scene_manager, XcSceneSniff);
        break;
    case XcMenuSaved:
        if(xc_menu_open_capture(app)) {
            scene_manager_next_scene(app->scene_manager, XcSceneSaved);
        }
        break;
    case XcMenuRadioSettings:
        scene_manager_next_scene(app->scene_manager, XcSceneSettings);
        break;
    case XcMenuExit:
        view_dispatcher_stop(app->view_dispatcher);
        break;
    case XcMenuDiscover:
        scene_manager_next_scene(app->scene_manager, XcSceneScan);
        break;
    default:
        break;
    }
    return true;
}

void xcomfort_scene_menu_on_exit(void* context) {
    XcApp* app = context;
    submenu_reset(app->submenu);
}
