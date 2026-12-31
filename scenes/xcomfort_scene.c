#include "xcomfort_scene.h"

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_enter,
static void (*const on_enter_handlers[])(void*) = {
#include "xcomfort_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_event,
static bool (*const on_event_handlers[])(void*, SceneManagerEvent) = {
#include "xcomfort_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_exit,
static void (*const on_exit_handlers[])(void*) = {
#include "xcomfort_scene_config.h"
};
#undef ADD_SCENE

const SceneManagerHandlers xcomfort_scene_handlers = {
    .on_enter_handlers = on_enter_handlers,
    .on_event_handlers = on_event_handlers,
    .on_exit_handlers = on_exit_handlers,
    .scene_num = XcSceneCount,
};
