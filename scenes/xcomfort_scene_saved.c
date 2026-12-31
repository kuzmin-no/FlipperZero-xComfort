/* Packets loaded from a file. The menu loads them before entering. */
#include "xc_packets.h"

void xcomfort_scene_saved_on_enter(void* context) {
    XcApp* app = context;
    app->capturing = false;
    app->browsing = true;
    xc_packets_refresh(app, NULL, true);
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewSniff);
}

bool xcomfort_scene_saved_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;
    if(event.type != SceneManagerEventTypeCustom) return false;
    return xc_packets_on_event(app, event.event);
}

void xcomfort_scene_saved_on_exit(void* context) {
    XcApp* app = context;
    app->browsing = false;
}
