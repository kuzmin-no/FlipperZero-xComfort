/* Access to the internal CC1101. Not thread safe: one thread at a time. While
 * the worker runs only the worker calls these functions; otherwise only the GUI
 * thread does. */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Nominal frequency, before calibration. */
#define XC_FREQUENCY_HZ 868300000UL

typedef enum {
    XcModuleInternal,
    XcModuleExternal,
} XcModule;

/* Loads and frees the firmware radio drivers. The external driver is a plugin
 * on the SD card. Call once per app run. */
void xc_radio_init(void);
void xc_radio_deinit(void);
/* Powers the module and looks for it. Only while the radio is stopped. */
bool xc_radio_external_connected(void);
/* Returns false if the selected module does not answer. */
bool xc_radio_start(XcModule module, uint32_t frequency_hz);
/* Safe to call when not started. */
void xc_radio_stop(void);
/* False when not started or the external module stopped answering. */
bool xc_radio_present(void);
/* Bytes waiting in the RX FIFO. */
uint8_t xc_radio_rx_count(bool* overflow);
/* Reads count (1..64) bytes from the RX FIFO. */
void xc_radio_read(uint8_t* data, uint8_t count);
float xc_radio_rssi(void);
/* Idle, flush, receive again. */
void xc_radio_restart_rx(void);

typedef enum {
    XcTxOk,
    XcTxNotAllowed, /* blocked by the region setting */
    XcTxFailed, /* FIFO underflow or timeout */
} XcTxResult;

/* Sends len (1..255) protocol bytes, CRC included. Blocks until sent and leaves
 * the radio idle. */
XcTxResult xc_radio_send(const uint8_t* data, size_t len);
