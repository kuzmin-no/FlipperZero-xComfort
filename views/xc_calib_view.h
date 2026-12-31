/* Frequency calibration TX screen: press and hold OK to transmit random data
 * on the shown frequency, release to stop. Press/release are reported as
 * XcEventTxStart/XcEventTxStop; Back goes to the scene manager. GUI thread
 * only. */
#pragma once

#include <gui/view.h>
#include <gui/view_dispatcher.h>

#include "../radio/xc_radio.h"

typedef struct XcCalibView XcCalibView;

XcCalibView* xc_calib_view_alloc(ViewDispatcher* view_dispatcher);
void xc_calib_view_free(XcCalibView* instance);
View* xc_calib_view_get_view(XcCalibView* instance);
/* status replaces the hold/transmitting line with a message (e.g. "Radio
 * error", "TX blocked by region") when non-NULL - the radio failed to start,
 * or the last send attempt did not actually go out. Pass NULL for the normal
 * "Hold OK"/"TRANSMITTING" display. The string is not copied: pass a literal
 * or other string with static storage duration. */
void xc_calib_view_update(
    XcCalibView* instance,
    XcModule module,
    uint32_t frequency_hz,
    bool transmitting,
    const char* status);
