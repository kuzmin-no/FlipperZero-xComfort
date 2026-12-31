#pragma once

#include <gui/scene_manager.h>

#define ADD_SCENE(prefix, name, id) XcScene##id,
typedef enum {
#include "xcomfort_scene_config.h"
    XcSceneCount,
} XcScene;
#undef ADD_SCENE

extern const SceneManagerHandlers xcomfort_scene_handlers;

#define ADD_SCENE(prefix, name, id)                                    \
    void prefix##_scene_##name##_on_enter(void* context);              \
    bool prefix##_scene_##name##_on_event(void* context, SceneManagerEvent event); \
    void prefix##_scene_##name##_on_exit(void* context);
#include "xcomfort_scene_config.h"
#undef ADD_SCENE
