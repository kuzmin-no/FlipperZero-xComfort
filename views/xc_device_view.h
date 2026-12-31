/* One discovered device with a "More" button. Left, Right and OK are reported
 * as XcEventPrev, XcEventNext and XcEventMore. GUI thread only. */
#pragma once

#include <gui/view.h>
#include <gui/view_dispatcher.h>

#include "../radio/xc_discovery.h"

typedef struct XcDeviceView XcDeviceView;

XcDeviceView* xc_device_view_alloc(ViewDispatcher* view_dispatcher);
void xc_device_view_free(XcDeviceView* instance);
View* xc_device_view_get_view(XcDeviceView* instance);
void xc_device_view_update(
    XcDeviceView* instance,
    const XcDevice* device,
    size_t index,
    size_t count);
