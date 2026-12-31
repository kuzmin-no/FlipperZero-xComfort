/* Receive thread. All functions are for the GUI thread. */
#pragma once

#include "../protocol/xc_protocol.h"

typedef struct XcWorker XcWorker;

/* Called on the worker thread after a frame is queued. */
typedef void (*XcWorkerCallback)(void* context);

XcWorker* xc_worker_alloc(void);
void xc_worker_free(XcWorker* worker);
/* The radio must already be started. */
void xc_worker_start(XcWorker* worker, XcWorkerCallback callback, void* context);
/* Blocks until the thread has ended. */
void xc_worker_stop(XcWorker* worker);
/* True after the radio module stopped answering; the thread has then quit and
 * the callback has been called. */
bool xc_worker_lost(XcWorker* worker);
bool xc_worker_take(XcWorker* worker, XcFrame* frame);
