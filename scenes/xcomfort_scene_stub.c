#include "../xcomfort_app.h"

void xcomfort_scene_stub_on_enter(void* context) {
    XcApp* app = context;
    widget_add_string_element(
        app->widget, 64, 32, AlignCenter, AlignCenter, FontPrimary, "Not implemented");
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewWidget);
}

bool xcomfort_scene_stub_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void xcomfort_scene_stub_on_exit(void* context) {
    XcApp* app = context;
    widget_reset(app->widget);
}
