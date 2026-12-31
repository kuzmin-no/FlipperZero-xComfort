#include "xc_sniff_view.h"
#include "../xcomfort_app.h"

#include <gui/elements.h>

#define XC_BYTES_PER_LINE 6
#define XC_VISIBLE_LINES  4

struct XcSniffView {
    View* view;
    ViewDispatcher* view_dispatcher;
};

typedef struct {
    XcFrame frame;
    size_t index;
    size_t count;
    size_t scroll;
    XcViewMode mode;
    uint32_t frequency_hz;
    const char* status;
} XcSniffModel;

static size_t xc_sniff_view_lines(const XcSniffModel* model) {
    if(model->count == 0) return 0;
    return (model->frame.len + XC_BYTES_PER_LINE - 1) / XC_BYTES_PER_LINE;
}

static void xc_sniff_view_draw(Canvas* canvas, void* context) {
    const XcSniffModel* model = context;
    char text[64];

    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);

    static const char* const mode_names[] = {"RX", "Stopped", "Saved"};
    const char* mode = mode_names[model->mode];
    if(model->count) {
        snprintf(
            text,
            sizeof(text),
            "%u/%u %s %ddBm L%u",
            (unsigned)(model->index + 1),
            (unsigned)model->count,
            mode,
            (int)model->frame.rssi,
            model->frame.len);
    } else {
        snprintf(
            text,
            sizeof(text),
            "%s %lu.%02lu MHz",
            mode,
            model->frequency_hz / 1000000UL,
            (model->frequency_hz % 1000000UL) / 10000UL);
    }
    canvas_draw_str(canvas, 0, 8, text);
    canvas_draw_line(canvas, 0, 10, 127, 10);

    const size_t lines = xc_sniff_view_lines(model);
    if(lines) {
        canvas_set_font(canvas, FontKeyboard);
        for(size_t row = 0; row < XC_VISIBLE_LINES && model->scroll + row < lines; row++) {
            size_t offset = (model->scroll + row) * XC_BYTES_PER_LINE;
            size_t count = model->frame.len - offset;
            if(count > XC_BYTES_PER_LINE) count = XC_BYTES_PER_LINE;
            size_t written =
                xc_format_hex(&model->frame.data[offset], count, text, sizeof(text));
            if(written) text[written - 1] = '\0'; /* drop the newline */
            canvas_draw_str(canvas, 2, 19 + row * 9, text);
        }
        if(lines > XC_VISIBLE_LINES) {
            elements_scrollbar_pos(
                canvas, 128, 12, 40, model->scroll, lines - XC_VISIBLE_LINES + 1);
        }
    } else {
        canvas_draw_str_aligned(
            canvas,
            64,
            32,
            AlignCenter,
            AlignCenter,
            model->mode == XcViewModeRx ? "Waiting..." : "No packets");
    }

    canvas_set_font(canvas, FontSecondary);
    const char* hint = model->status;
    if(!hint) {
        if(model->mode == XcViewModeRx) {
            hint = "OK: stop";
        } else if(model->mode == XcViewModeSaved) {
            hint = "Hold OK: send";
        } else {
            hint = model->count ? "OK: scan  Hold OK: send" : "OK: scan";
        }
    }
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, hint);
}

static void xc_sniff_view_scroll(XcSniffView* instance, int step) {
    with_view_model(
        instance->view,
        XcSniffModel * model,
        {
            size_t lines = xc_sniff_view_lines(model);
            if(step < 0 && model->scroll > 0) model->scroll--;
            if(step > 0 && model->scroll + XC_VISIBLE_LINES < lines) model->scroll++;
        },
        true);
}

static bool xc_sniff_view_input(InputEvent* event, void* context) {
    XcSniffView* instance = context;

    if(event->key == InputKeyOk) {
        /* Short and Long exclude each other, so a send never also toggles. */
        if(event->type == InputTypeShort) {
            view_dispatcher_send_custom_event(instance->view_dispatcher, XcEventToggle);
        } else if(event->type == InputTypeLong) {
            view_dispatcher_send_custom_event(instance->view_dispatcher, XcEventSend);
        }
        return true;
    }

    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;

    switch(event->key) {
    case InputKeyLeft:
        view_dispatcher_send_custom_event(instance->view_dispatcher, XcEventPrev);
        return true;
    case InputKeyRight:
        view_dispatcher_send_custom_event(instance->view_dispatcher, XcEventNext);
        return true;
    case InputKeyUp:
        xc_sniff_view_scroll(instance, -1);
        return true;
    case InputKeyDown:
        xc_sniff_view_scroll(instance, 1);
        return true;
    default:
        return false; /* Back goes to the scene manager */
    }
}

XcSniffView* xc_sniff_view_alloc(ViewDispatcher* view_dispatcher) {
    XcSniffView* instance = malloc(sizeof(XcSniffView));
    instance->view_dispatcher = view_dispatcher;
    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(XcSniffModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, xc_sniff_view_draw);
    view_set_input_callback(instance->view, xc_sniff_view_input);
    return instance;
}

void xc_sniff_view_free(XcSniffView* instance) {
    view_free(instance->view);
    free(instance);
}

View* xc_sniff_view_get_view(XcSniffView* instance) {
    return instance->view;
}

void xc_sniff_view_update(
    XcSniffView* instance,
    const XcFrame* frame,
    size_t index,
    size_t count,
    XcViewMode mode,
    uint32_t frequency_hz,
    const char* status,
    bool reset_scroll) {
    with_view_model(
        instance->view,
        XcSniffModel * model,
        {
            if(frame) model->frame = *frame;
            model->index = index;
            model->count = frame ? count : 0;
            model->mode = mode;
            model->frequency_hz = frequency_hz;
            model->status = status;
            if(reset_scroll) model->scroll = 0;
        },
        true);
}
