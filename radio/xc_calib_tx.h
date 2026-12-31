/* Continuous random-data transmission for frequency calibration against an
 * external SDR. All functions are for the GUI thread, except where noted. */
#pragma once

#include "xc_radio.h"
#include <stdbool.h>

typedef struct XcCalibTx XcCalibTx;

/* Called on the sending thread when xc_calib_tx_result changes - e.g. the
 * region blocks TX, or the module stops answering - so the GUI thread can
 * show it. Only sends a custom event from here; do not touch the GUI. */
typedef void (*XcCalibTxCallback)(void* context);

XcCalibTx* xc_calib_tx_alloc(void);
void xc_calib_tx_free(XcCalibTx* calib);
/* Starts the radio at module/frequency_hz and the sending thread (idle until
 * xc_calib_tx_set_active). False if the radio did not start. */
bool xc_calib_tx_start(
    XcCalibTx* calib,
    XcModule module,
    uint32_t frequency_hz,
    XcCalibTxCallback callback,
    void* context);
/* Stops the thread and the radio. Safe to call when not started. */
void xc_calib_tx_stop(XcCalibTx* calib);
/* Starts/stops sending random packets back-to-back, as fast as the radio
 * allows. Only valid while started. */
void xc_calib_tx_set_active(XcCalibTx* calib, bool active);
/* Of the most recent send attempt while active; XcTxOk before the first one
 * or once a fresh xc_calib_tx_set_active(true) has reset it. */
XcTxResult xc_calib_tx_result(const XcCalibTx* calib);
