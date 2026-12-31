#include "xc_device_view.h"
#include "../xcomfort_app.h"
#include "../protocol/xc_device_types.h"

#include <gui/elements.h>

#define XC_NAME_LINES 3
#define XC_NAME_WIDTH 126

struct XcDeviceView {
    View* view;
    ViewDispatcher* view_dispatcher;
};

typedef struct {
    XcDevice device;
    size_t index;
    size_t count;
} XcDeviceModel;

/* Word wraps the name into at most XC_NAME_LINES lines. */
static void xc_device_view_draw_name(Canvas* canvas, const char* name, int32_t y) {
    for(int line = 0; line < XC_NAME_LINES && *name; line++) {
        char text[48];
        size_t len = 0;
        size_t space = 0;
        while(name[len] && len < sizeof(text) - 1) {
            text[len] = name[len];
            text[len + 1] = '\0';
            if(canvas_string_width(canvas, text) > XC_NAME_WIDTH) break;
            if(name[len] == ' ') space = len;
            len++;
        }
        if(name[len] && space) len = space; /* break between words */
        text[len] = '\0';
        canvas_draw_str(canvas, 1, y + line * 8, text);
        name += len;
        while(*name == ' ') name++;
    }
}

static void xc_device_view_draw(Canvas* canvas, void* context) {
    const XcDeviceModel* model = context;
    const XcDevice* device = &model->device;
    char text[48];

    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);

    snprintf(text, sizeof(text), "SN %lu", device->serial);
    canvas_draw_str(canvas, 1, 8, text);
    snprintf(
        text,
        sizeof(text),
        "%u/%u",
        (unsigned)(model->index + 1),
        (unsigned)model->count);
    canvas_draw_str_aligned(canvas, 127, 8, AlignRight, AlignBottom, text);

    if(device->has_info) {
        snprintf(text, sizeof(text), "Type 0x%02X  %ddBm", device->type, (int)device->rssi);
        canvas_draw_str(canvas, 1, 16, text);
        snprintf(
            text,
            sizeof(text),
            "SW %u.%u  HW %u.%u",
            device->sw_major,
            device->sw_minor,
            device->hw_major,
            device->hw_minor);
        canvas_draw_str(canvas, 1, 24, text);
        xc_device_view_draw_name(canvas, xc_device_type_name(device->type), 33);
    } else {
        snprintf(text, sizeof(text), "Type ?  %ddBm", (int)device->rssi);
        canvas_draw_str(canvas, 1, 16, text);
        canvas_draw_str(canvas, 1, 33, "No EEPROM reply");
    }

    elements_button_center(canvas, "More");
}

static bool xc_device_view_input(InputEvent* event, void* context) {
    XcDeviceView* instance = context;
    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;

    uint32_t custom;
    if(event->key == InputKeyLeft) {
        custom = XcEventPrev;
    } else if(event->key == InputKeyRight) {
        custom = XcEventNext;
    } else if(event->key == InputKeyOk && event->type == InputTypeShort) {
        custom = XcEventMore;
    } else {
        return false; /* Back goes to the scene manager */
    }
    view_dispatcher_send_custom_event(instance->view_dispatcher, custom);
    return true;
}

XcDeviceView* xc_device_view_alloc(ViewDispatcher* view_dispatcher) {
    XcDeviceView* instance = malloc(sizeof(XcDeviceView));
    instance->view_dispatcher = view_dispatcher;
    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(XcDeviceModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, xc_device_view_draw);
    view_set_input_callback(instance->view, xc_device_view_input);
    return instance;
}

void xc_device_view_free(XcDeviceView* instance) {
    view_free(instance->view);
    free(instance);
}

View* xc_device_view_get_view(XcDeviceView* instance) {
    return instance->view;
}

void xc_device_view_update(
    XcDeviceView* instance,
    const XcDevice* device,
    size_t index,
    size_t count) {
    with_view_model(
        instance->view,
        XcDeviceModel * model,
        {
            model->device = *device;
            model->index = index;
            model->count = count;
        },
        true);
}
