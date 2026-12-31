/* Finds devices (specification section 12) on its own thread, which owns the
 * radio while it runs. All functions are for the GUI thread. */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "xc_radio.h"
#include <storage/storage.h>

#define XC_MAX_DEVICES 32

/* Total bytes read by Dump EEPROM (xc_discovery_progress counts up to this). */
#define XC_EEPROM_SIZE 8192u

typedef struct {
    uint32_t serial;
    float rssi; /* of the scan reply */
    bool has_info; /* the fields below were read from EEPROM */
    uint8_t type;
    uint8_t sw_major, sw_minor;
    uint8_t hw_major, hw_minor;
} XcDevice;

typedef enum {
    XcDiscoveryRunning,
    XcDiscoveryDone,
    XcDiscoveryRadioError,
    XcDiscoveryTxBlocked,
    XcDiscoveryModuleLost,
    /* also used to report the result of an action below */
    XcActionOk,
    XcActionNoReply,
    XcActionStorageError,
} XcDiscoveryState;

typedef enum {
    XcActionOn,
    XcActionOff,
    XcActionClearPassword,
    XcActionDumpEeprom,
    XcActionDetails,
} XcAction;

typedef struct XcDiscovery XcDiscovery;

/* Called on the discovery thread when the state or device count changes. */
typedef void (*XcDiscoveryCallback)(void* context);

/* storage is kept only for Dump EEPROM; pass NULL if that action is unused. */
XcDiscovery* xc_discovery_alloc(Storage* storage);
void xc_discovery_free(XcDiscovery* discovery);
void xc_discovery_start(
    XcDiscovery* discovery,
    XcModule module,
    uint32_t frequency_hz,
    XcDiscoveryCallback callback,
    void* context);
/* Runs one action on a single, already known device. file_name receives the
 * dump's file name for XcActionDumpEeprom; pass NULL otherwise. Progress (bytes
 * read so far) is available from xc_discovery_progress while running. */
void xc_discovery_start_action(
    XcDiscovery* discovery,
    XcModule module,
    uint32_t frequency_hz,
    uint32_t destination,
    XcAction action,
    FuriString* file_name,
    XcDiscoveryCallback callback,
    void* context);
uint32_t xc_discovery_progress(const XcDiscovery* discovery);
/* Valid after xc_discovery_state(discovery) == XcActionOk for XcActionDetails.
 * Null-terminated; read from EEPROM as text that ends at the first 0x00
 * byte, or runs the full field length if there is none. */
const char* xc_discovery_details_description(const XcDiscovery* discovery);
const char* xc_discovery_details_product(const XcDiscovery* discovery);
/* Blocks until the thread has ended. Safe to call twice. */
void xc_discovery_stop(XcDiscovery* discovery);
XcDiscoveryState xc_discovery_state(const XcDiscovery* discovery);
size_t xc_discovery_count(const XcDiscovery* discovery);
/* Only after xc_discovery_stop. NULL if out of range. */
const XcDevice* xc_discovery_device(const XcDiscovery* discovery, size_t index);
