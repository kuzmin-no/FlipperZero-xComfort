/* "Freq calib." TX test: holding OK sends random data on the calibrated
 * frequency continuously, for lining it up against an external SDR. Reached
 * from Radio Settings by pressing OK on "Freq calib." (xcomfort_scene_settings.c). */
#include "../xcomfort_app.h"

/* Whether the radio actually started - kept in the scene's own state so
 * Press/Release/Result events are ignored if it didn't (xc_calib_tx_stop in
 * on_exit is still safe to call either way, since it is a no-op when the
 * thread was never started). */
#define XC_CALIB_OK   1
#define XC_CALIB_FAIL 0

static void xc_calib_refresh(XcApp* app, bool transmitting, const char* status) {
    xc_calib_view_update(
        app->calib_view,
        app->settings.module,
        xc_settings_frequency(&app->settings, app->settings.module),
        transmitting,
        status);
}

/* Runs on the calib_tx thread: only wakes the GUI thread. */
static void xc_calib_tx_callback(void* context) {
    XcApp* app = context;
    if(!app->calib_pending) {
        app->calib_pending = true;
        view_dispatcher_send_custom_event(app->view_dispatcher, XcEventTxResult);
    }
}

void xcomfort_scene_calibration_tx_on_enter(void* context) {
    XcApp* app = context;
    const XcModule module = app->settings.module;
    const uint32_t frequency = xc_settings_frequency(&app->settings, module);
    app->calib_pending = false;
    const bool ok = xc_calib_tx_start(app->calib_tx, module, frequency, xc_calib_tx_callback, app);
    scene_manager_set_scene_state(
        app->scene_manager, XcSceneCalibrationTx, ok ? XC_CALIB_OK : XC_CALIB_FAIL);
    xc_calib_refresh(app, false, ok ? NULL : "Radio error");
    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewCalibration);
}

bool xcomfort_scene_calibration_tx_on_event(void* context, SceneManagerEvent event) {
    XcApp* app = context;
    if(event.type != SceneManagerEventTypeCustom) return false;

    const bool ok =
        scene_manager_get_scene_state(app->scene_manager, XcSceneCalibrationTx) == XC_CALIB_OK;

    if(event.event == XcEventTxStart || event.event == XcEventTxStop) {
        if(ok) {
            const bool transmitting = event.event == XcEventTxStart;
            xc_calib_tx_set_active(app->calib_tx, transmitting);
            /* Optimistic: assume it's working until XcEventTxResult says
             * otherwise, so holding OK shows TRANSMITTING immediately. */
            xc_calib_refresh(app, transmitting, NULL);
        }
        return true;
    }
    if(event.event == XcEventTxResult) {
        app->calib_pending = false;
        if(ok) {
            const XcTxResult result = xc_calib_tx_result(app->calib_tx);
            const char* status = result == XcTxNotAllowed  ? "TX blocked by region" :
                                  result == XcTxFailed      ? "Radio error" :
                                                               NULL;
            xc_calib_refresh(app, status == NULL, status);
        }
        return true;
    }
    return false;
}

void xcomfort_scene_calibration_tx_on_exit(void* context) {
    XcApp* app = context;
    xc_calib_tx_stop(app->calib_tx);
}
