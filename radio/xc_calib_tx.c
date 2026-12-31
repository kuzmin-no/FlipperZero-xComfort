#include "xc_calib_tx.h"

#include <furi.h>
#include <furi_hal_random.h>

#define XC_CALIB_TX_LEN  32u
#define XC_CALIB_IDLE_MS 10

struct XcCalibTx {
    FuriThread* thread;
    volatile bool running;
    volatile bool active;
    volatile XcTxResult result;
    XcCalibTxCallback callback;
    void* context;
};

static int32_t xc_calib_tx_thread(void* context) {
    XcCalibTx* calib = context;
    uint8_t data[XC_CALIB_TX_LEN];
    while(calib->running) {
        if(calib->active) {
            furi_hal_random_fill_buf(data, sizeof(data));
            const XcTxResult result = xc_radio_send(data, sizeof(data));
            if(result != calib->result) {
                calib->result = result;
                calib->callback(calib->context);
            }
            if(result != XcTxOk) {
                furi_delay_ms(XC_CALIB_IDLE_MS);
            }
        } else {
            furi_delay_ms(XC_CALIB_IDLE_MS);
        }
    }
    return 0;
}

XcCalibTx* xc_calib_tx_alloc(void) {
    XcCalibTx* calib = malloc(sizeof(XcCalibTx));
    calib->thread = furi_thread_alloc_ex("XcCalibTx", 1024, xc_calib_tx_thread, calib);
    calib->running = false;
    calib->active = false;
    calib->result = XcTxOk;
    return calib;
}

void xc_calib_tx_free(XcCalibTx* calib) {
    furi_check(!calib->running);
    furi_thread_free(calib->thread);
    free(calib);
}

bool xc_calib_tx_start(
    XcCalibTx* calib,
    XcModule module,
    uint32_t frequency_hz,
    XcCalibTxCallback callback,
    void* context) {
    furi_check(!calib->running);
    if(!xc_radio_start(module, frequency_hz)) return false;
    calib->active = false;
    calib->result = XcTxOk;
    calib->callback = callback;
    calib->context = context;
    calib->running = true;
    furi_thread_start(calib->thread);
    return true;
}

void xc_calib_tx_stop(XcCalibTx* calib) {
    if(!calib->running) return;
    calib->running = false;
    furi_thread_join(calib->thread);
    xc_radio_stop();
}

void xc_calib_tx_set_active(XcCalibTx* calib, bool active) {
    calib->active = active;
    if(active) calib->result = XcTxOk;
}

XcTxResult xc_calib_tx_result(const XcCalibTx* calib) {
    return calib->result;
}
