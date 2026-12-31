/* Browses the discovered devices. */
#include "../xcomfort_app.h"

static void xc_devices_show(XcApp* app) {
    const XcDevice* device = xc_discovery_device(app->discovery, app->device_index);
    if(device) {
        xc_device_view_update(
            app->device_view, device, app->device_index, xc_discovery_count(app->discovery));
    }
}

void xcomfort_scene_devices_on_enter(void* context) {
    XcApp* app = context;
    xc_devices_show(app);
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewDevice);
}

bool xcomfort_scene_devices_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;
    if(event.type == SceneManagerEventTypeBack) {
        /* Skip the scan scene, which would start a new scan. */
        scene_manager_search_and_switch_to_previous_scene(app->scene_manager, XcSceneMenu);
        return true;
    }
    if(event.type != SceneManagerEventTypeCustom) return false;

    switch(event.event) {
    case XcEventPrev:
        if(app->device_index > 0) app->device_index--;
        xc_devices_show(app);
        return true;
    case XcEventNext:
        if(app->device_index + 1 < xc_discovery_count(app->discovery)) app->device_index++;
        xc_devices_show(app);
        return true;
    case XcEventMore:
        scene_manager_set_scene_state(app->scene_manager, XcSceneMore, 0);
        scene_manager_next_scene(app->scene_manager, XcSceneMore);
        return true;
    default:
        return false;
    }
}

void xcomfort_scene_devices_on_exit(void* context) {
    UNUSED(context);
}
