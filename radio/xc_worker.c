#include "xc_worker.h"
#include "xc_radio.h"
#include "xc_rx.h"

#include <furi.h>

#define TAG "XcWorker"

#define XC_POLL_MS          2
#define XC_QUEUE_DEPTH      8

struct XcWorker {
    FuriThread* thread;
    FuriMessageQueue* queue;
    volatile bool running;
    volatile bool lost;
    XcWorkerCallback callback;
    void* context;
    uint32_t dropped;

    XcRx rx; /* worker thread only */
};

static void xc_worker_poll(XcWorker* worker) {
    if(!xc_rx_poll(&worker->rx)) return;
    if(furi_message_queue_put(worker->queue, &worker->rx.frame, 0) == FuriStatusOk) {
        worker->callback(worker->context);
    } else {
        FURI_LOG_W(TAG, "Queue full, %lu frames dropped", ++worker->dropped);
    }
}

static int32_t xc_worker_thread(void* context) {
    XcWorker* worker = context;
    while(worker->running) {
        if(!xc_radio_present()) {
            worker->lost = true;
            worker->callback(worker->context);
            break;
        }
        xc_worker_poll(worker);
        furi_delay_ms(XC_POLL_MS);
    }
    return 0;
}

XcWorker* xc_worker_alloc(void) {
    XcWorker* worker = malloc(sizeof(XcWorker));
    worker->queue = furi_message_queue_alloc(XC_QUEUE_DEPTH, sizeof(XcFrame));
    worker->thread = furi_thread_alloc_ex("XcWorker", 2048, xc_worker_thread, worker);
    worker->running = false;
    return worker;
}

void xc_worker_free(XcWorker* worker) {
    furi_check(!worker->running);
    furi_thread_free(worker->thread);
    furi_message_queue_free(worker->queue);
    free(worker);
}

void xc_worker_start(XcWorker* worker, XcWorkerCallback callback, void* context) {
    furi_check(!worker->running);
    furi_message_queue_reset(worker->queue);
    worker->callback = callback;
    worker->context = context;
    worker->dropped = 0;
    xc_rx_reset(&worker->rx);
    worker->lost = false;
    worker->running = true;
    furi_thread_start(worker->thread);
}

void xc_worker_stop(XcWorker* worker) {
    if(!worker->running) return;
    worker->running = false;
    furi_thread_join(worker->thread);
}

bool xc_worker_lost(XcWorker* worker) {
    return worker->lost;
}

bool xc_worker_take(XcWorker* worker, XcFrame* frame) {
    return furi_message_queue_get(worker->queue, frame, 0) == FuriStatusOk;
}
