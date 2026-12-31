#include "xc_calib_view.h"
#include "../xcomfort_app.h"

struct XcCalibView {
    View* view;
    ViewDispatcher* view_dispatcher;
};

typedef struct {
    XcModule module;
    uint32_t frequency_hz;
    bool transmitting;
    const char* status; /* NULL for the normal hold/transmitting display */
} XcCalibModel;

static void xc_calib_view_draw(Canvas* canvas, void* context) {
    const XcCalibModel* model = context;
    char text[32];

    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 1, 8, "Freq calib. TX");

    snprintf(
        text,
        sizeof(text),
        "%s  %lu.%02lu MHz",
        model->module == XcModuleExternal ? "Ext" : "Int",
        model->frequency_hz / 1000000UL,
        (model->frequency_hz % 1000000UL) / 10000UL);
    canvas_draw_str(canvas, 1, 20, text);

    if(model->status) {
        canvas_draw_str_aligned(canvas, 64, 39, AlignCenter, AlignCenter, model->status);
        return;
    }

    if(model->transmitting) {
        canvas_draw_box(canvas, 0, 28, 128, 22);
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_str_aligned(canvas, 64, 39, AlignCenter, AlignCenter, "TRANSMITTING");
        canvas_set_color(canvas, ColorBlack);
    } else {
        canvas_draw_str_aligned(canvas, 64, 39, AlignCenter, AlignCenter, "Hold OK to transmit");
    }
    canvas_draw_str_aligned(canvas, 64, 58, AlignCenter, AlignBottom, "Release to stop");
}

static bool xc_calib_view_input(InputEvent* event, void* context) {
    XcCalibView* instance = context;
    if(event->key != InputKeyOk) return false; /* Back goes to the scene manager */

    if(event->type == InputTypePress) {
        view_dispatcher_send_custom_event(instance->view_dispatcher, XcEventTxStart);
    } else if(event->type == InputTypeRelease) {
        view_dispatcher_send_custom_event(instance->view_dispatcher, XcEventTxStop);
    }
    return true;
}

XcCalibView* xc_calib_view_alloc(ViewDispatcher* view_dispatcher) {
    XcCalibView* instance = malloc(sizeof(XcCalibView));
    instance->view_dispatcher = view_dispatcher;
    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(XcCalibModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, xc_calib_view_draw);
    view_set_input_callback(instance->view, xc_calib_view_input);
    return instance;
}

void xc_calib_view_free(XcCalibView* instance) {
    view_free(instance->view);
    free(instance);
}

View* xc_calib_view_get_view(XcCalibView* instance) {
    return instance->view;
}

void xc_calib_view_update(
    XcCalibView* instance,
    XcModule module,
    uint32_t frequency_hz,
    bool transmitting,
    const char* status) {
    with_view_model(
        instance->view,
        XcCalibModel * model,
        {
            model->module = module;
            model->frequency_hz = frequency_hz;
            model->transmitting = transmitting;
            model->status = status;
        },
        true);
}
