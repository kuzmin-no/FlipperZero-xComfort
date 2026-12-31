/* "More" for one device: Details, Manage (actuators only), Dump EEPROM,
 * Clear password. Manage expands into a second-level submenu with On and
 * Off, shown in place (no scene change), so Back from it returns to the
 * top level. */
#include "../xcomfort_app.h"
#include "../protocol/xc_device_types.h"

#define XC_MORE_LEVEL_TOP    0
#define XC_MORE_LEVEL_MANAGE 1

typedef enum {
    XcMoreDetails,
    XcMoreManage,
    XcMoreDumpEeprom,
    XcMoreClearPassword,
} XcMoreItem;

typedef enum {
    XcManageOn,
    XcManageOff,
} XcManageItem;

static void xc_more_callback(void* context, uint32_t index) {
    XcApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void xc_more_show_top(XcApp* app) {
    submenu_reset(app->submenu);
    const XcDevice* device = xc_discovery_device(app->discovery, app->device_index);
    furi_check(device);
    submenu_set_header(app->submenu, app->dialog_text);
    submenu_add_item(app->submenu, "Details", XcMoreDetails, xc_more_callback, app);
    if(device->has_info && xc_device_type_is_actuator(device->type)) {
        submenu_add_item(app->submenu, "Manage", XcMoreManage, xc_more_callback, app);
    }
    submenu_add_item(app->submenu, "Dump EEPROM", XcMoreDumpEeprom, xc_more_callback, app);
    submenu_add_item(app->submenu, "Clear password", XcMoreClearPassword, xc_more_callback, app);
    scene_manager_set_scene_state(app->scene_manager, XcSceneMore, XC_MORE_LEVEL_TOP);
}

static void xc_more_show_manage(XcApp* app) {
    submenu_reset(app->submenu);
    submenu_set_header(app->submenu, "Manage");
    submenu_add_item(app->submenu, "On", XcManageOn, xc_more_callback, app);
    submenu_add_item(app->submenu, "Off", XcManageOff, xc_more_callback, app);
    scene_manager_set_scene_state(app->scene_manager, XcSceneMore, XC_MORE_LEVEL_MANAGE);
}

void xcomfort_scene_more_on_enter(void* context) {
    XcApp* app = context;
    const XcDevice* device = xc_discovery_device(app->discovery, app->device_index);
    furi_check(device);
    snprintf(app->dialog_text, sizeof(app->dialog_text), "SN %lu", device->serial);
    /* Re-entering (e.g. back from Action) restores whichever level was shown. */
    if(scene_manager_get_scene_state(app->scene_manager, XcSceneMore) ==
       XC_MORE_LEVEL_MANAGE) {
        xc_more_show_manage(app);
    } else {
        xc_more_show_top(app);
    }
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewSubmenu);
}

bool xcomfort_scene_more_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;
    const bool in_manage =
        scene_manager_get_scene_state(app->scene_manager, XcSceneMore) ==
        XC_MORE_LEVEL_MANAGE;

    if(event.type == SceneManagerEventTypeBack && in_manage) {
        xc_more_show_top(app);
        return true;
    }
    if(event.type != SceneManagerEventTypeCustom) return false;

    if(in_manage) {
        if(event.event == XcManageOn || event.event == XcManageOff) {
            app->pending_action = event.event == XcManageOn ? XcActionOn : XcActionOff;
            scene_manager_next_scene(app->scene_manager, XcSceneAction);
            return true;
        }
        return false;
    }

    switch(event.event) {
    case XcMoreDetails:
        app->pending_action = XcActionDetails;
        scene_manager_next_scene(app->scene_manager, XcSceneAction);
        return true;
    case XcMoreManage:
        xc_more_show_manage(app);
        return true;
    case XcMoreDumpEeprom:
        app->pending_action = XcActionDumpEeprom;
        scene_manager_next_scene(app->scene_manager, XcSceneAction);
        return true;
    case XcMoreClearPassword:
        scene_manager_next_scene(app->scene_manager, XcSceneClearPassword);
        return true;
    default:
        return false;
    }
}

void xcomfort_scene_more_on_exit(void* context) {
    XcApp* app = context;
    submenu_reset(app->submenu);
}
