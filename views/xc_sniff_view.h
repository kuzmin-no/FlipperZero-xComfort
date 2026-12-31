/* Shows one captured frame. OK, Left and Right are reported to the scene as
 * custom events; Up and Down scroll long frames. GUI thread only. */
#pragma once

#include <gui/view.h>
#include <gui/view_dispatcher.h>

#include "../protocol/xc_protocol.h"

typedef struct XcSniffView XcSniffView;

typedef enum {
    XcViewModeRx, /* capturing */
    XcViewModeStopped,
    XcViewModeSaved, /* packets loaded from a file */
} XcViewMode;

XcSniffView* xc_sniff_view_alloc(ViewDispatcher* view_dispatcher);
void xc_sniff_view_free(XcSniffView* instance);
View* xc_sniff_view_get_view(XcSniffView* instance);

/* frame may be NULL if nothing is captured. index starts at 0. status replaces
 * the key hints and may be NULL; it must point to a constant string. Scrolling
 * returns to the top when reset_scroll is set. */
void xc_sniff_view_update(
    XcSniffView* instance,
    const XcFrame* frame,
    size_t index,
    size_t count,
    XcViewMode mode,
    uint32_t frequency_hz,
    const char* status,
    bool reset_scroll);
