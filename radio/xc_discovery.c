#include "xc_discovery.h"
#include "xc_rx.h"
#include "../protocol/xc_packet.h"

#include <flipper_format/flipper_format.h>

#include <furi.h>
#include <string.h>

#define TAG "XcDiscovery"

#define XC_SCAN_WINDOW_MS  1000
#define XC_REPLY_WINDOW_MS 300
/* The configuration interface sends unicast requests twice, we allow a third. */
#define XC_ATTEMPTS        3
#define XC_MAX_ROUNDS      10
#define XC_POLL_MS         2
/* Most devices answer an EEPROM read with 16 bytes; some only ever reply with
 * 8. Start at 16 for speed and fall back to whatever the device actually
 * sends (xc_discovery_dump_eeprom). */
#define XC_EEPROM_CHUNK_MAX 16u
#define XC_DUMP_DIR        EXT_PATH("apps_data/xcomfort/eeprom")

/* XcActionDetails fields, per the device's EEPROM memory map. */
#define XC_DETAILS_DESCRIPTION_ADDRESS 0x0032u
#define XC_DETAILS_DESCRIPTION_LENGTH  22u
#define XC_DETAILS_PRODUCT_ADDRESS     0x0140u
#define XC_DETAILS_PRODUCT_LENGTH      16u

struct XcDiscovery {
    FuriThread* thread;
    volatile bool running;
    volatile XcDiscoveryState state;
    volatile size_t count;
    XcDevice devices[XC_MAX_DEVICES];

    XcModule module;
    uint32_t frequency_hz;
    XcDiscoveryCallback callback;
    void* context;

    XcRx rx; /* discovery thread only */
    uint8_t request[XC_FRAME_MAX];
    uint8_t counter; /* telegram number, one for all destinations */

    Storage* storage;
    bool is_action;
    XcAction action;
    uint32_t action_destination;
    FuriString* file_name; /* not owned */
    volatile uint32_t progress;

    /* XcActionDetails result, valid once state == XcActionOk. */
    char details_description[XC_DETAILS_DESCRIPTION_LENGTH + 1];
    char details_product[XC_DETAILS_PRODUCT_LENGTH + 1];
};

typedef bool (*XcReplyHandler)(XcDiscovery* discovery, const XcPacket* packet, void* context);

/* Context for xc_discovery_on_memory: buffer must hold at least `requested`
 * bytes; `actual` is filled in with what the device actually sent. address is
 * the address of this specific request, checked against the reply. */
typedef struct {
    uint8_t* buffer;
    uint16_t address;
    uint8_t requested;
    uint8_t actual;
} XcMemoryChunk;

/* Sets an error state. Returns false so callers can return it. */
static bool xc_discovery_fail(XcDiscovery* discovery, XcDiscoveryState state) {
    discovery->state = state;
    return false;
}

static bool xc_discovery_set_ok(XcDiscovery* discovery) {
    discovery->state = XcActionOk;
    return true;
}

static bool xc_discovery_active(const XcDiscovery* discovery) {
    return discovery->running && discovery->state == XcDiscoveryRunning;
}

static bool xc_discovery_send(XcDiscovery* discovery, size_t len) {
    const XcTxResult result = xc_radio_send(discovery->request, len);
    if(result == XcTxNotAllowed) return xc_discovery_fail(discovery, XcDiscoveryTxBlocked);
    if(!xc_radio_present()) return xc_discovery_fail(discovery, XcDiscoveryModuleLost);
    if(result != XcTxOk) return xc_discovery_fail(discovery, XcDiscoveryRadioError);
    xc_rx_reset(&discovery->rx);
    xc_radio_restart_rx();
    return true;
}

/* Passes valid packets to the handler until it returns true or time is up. */
static bool xc_discovery_listen(
    XcDiscovery* discovery,
    uint32_t window_ms,
    XcReplyHandler handler,
    void* context) {
    const uint32_t started = furi_get_tick();
    while(xc_discovery_active(discovery) &&
          furi_get_tick() - started < furi_ms_to_ticks(window_ms)) {
        if(!xc_radio_present()) {
            return xc_discovery_fail(discovery, XcDiscoveryModuleLost);
        }
        if(xc_rx_poll(&discovery->rx) && discovery->rx.frame.crc_ok) {
            XcPacket packet;
            const XcFrame* frame = &discovery->rx.frame;
            if(xc_packet_parse(frame->data, frame->len, &packet)) {
                FURI_LOG_I(
                    TAG,
                    "RX msg %02X from %lu to %lu",
                    packet.message_type,
                    packet.source,
                    packet.destination);
                if(packet.destination == XC_OWN_SERIAL && handler(discovery, &packet, context)) {
                    return true;
                }
            }
        }
        furi_delay_ms(XC_POLL_MS);
    }
    return false;
}

static bool xc_discovery_is_answer(const XcPacket* packet, uint8_t message_type) {
    return packet->message_type == message_type &&
           (packet->class_flags & XC_CLASS_MASK) == XC_CLASS_ANSWER;
}

/* Collects every scan reply; never ends the window early. */
static bool
    xc_discovery_on_scan_reply(XcDiscovery* discovery, const XcPacket* packet, void* context) {
    UNUSED(context);
    if(!xc_discovery_is_answer(packet, XC_MSG_ALLIVE)) return false;
    if(packet->data_type != XC_DATA_NONE || !packet->source) return false;
    for(size_t i = 0; i < discovery->count; i++) {
        if(discovery->devices[i].serial == packet->source) return false;
    }
    if(discovery->count == XC_MAX_DEVICES) return false;

    XcDevice* device = &discovery->devices[discovery->count];
    memset(device, 0, sizeof(XcDevice));
    device->serial = packet->source;
    device->rssi = discovery->rx.frame.rssi;
    discovery->count++;
    discovery->callback(discovery->context);
    return false;
}

static bool xc_discovery_on_ack(XcDiscovery* discovery, const XcPacket* packet, void* context) {
    UNUSED(discovery);
    const XcDevice* device = context;
    return packet->message_type == XC_MSG_ACK && packet->source == device->serial;
}

/* Collects one EEPROM chunk into context (an XcMemoryChunk). The device may
 * answer with fewer bytes than requested (e.g. 8 instead of 16). */
static bool
    xc_discovery_on_memory(XcDiscovery* discovery, const XcPacket* packet, void* context) {
    XcMemoryChunk* chunk = context;
    if(!xc_discovery_is_answer(packet, XC_MSG_GET_EEPROM)) return false;
    if(packet->source != discovery->action_destination) return false;
    uint8_t count = 0;
    const uint8_t* data = xc_packet_memory_partial(packet, chunk->address, chunk->requested, &count);
    if(!data) return false;
    memcpy(chunk->buffer, data, count);
    chunk->actual = count;
    return true;
}

/* The device confirms a write by echoing MSG_SET_EEPROM back as an Answer,
 * not with a generic MSG_ACK - so xc_discovery_on_ack does not match it. */
static bool
    xc_discovery_on_eeprom_write_ack(XcDiscovery* discovery, const XcPacket* packet, void* context) {
    UNUSED(discovery);
    const XcDevice* device = context;
    if(!xc_discovery_is_answer(packet, XC_MSG_SET_EEPROM)) return false;
    if(packet->source != device->serial) return false;
    return xc_packet_memory(packet, 0x001E, 1) != NULL;
}

static bool xc_discovery_on_info(XcDiscovery* discovery, const XcPacket* packet, void* context) {
    UNUSED(discovery);
    XcDevice* device = context;
    if(!xc_discovery_is_answer(packet, XC_MSG_GET_EEPROM)) return false;
    if(packet->source != device->serial) return false;
    const uint8_t* info = xc_packet_memory(packet, XC_INFO_ADDRESS, XC_INFO_LENGTH);
    if(!info) return false;

    device->type = info[0];
    device->sw_major = info[2];
    device->sw_minor = info[3];
    device->hw_major = info[4];
    device->hw_minor = info[5];
    device->has_info = true;
    return true;
}

/* Sends the prepared request, repeating it unchanged until answered. context is
 * passed straight to handler: an XcDevice* for on_ack/on_info, a uint8_t[8]
 * buffer for on_memory. */
static bool xc_discovery_request(
    XcDiscovery* discovery,
    size_t len,
    XcReplyHandler handler,
    void* context) {
    for(int attempt = 0; attempt < XC_ATTEMPTS && xc_discovery_active(discovery); attempt++) {
        if(!xc_discovery_send(discovery, len)) return false;
        if(xc_discovery_listen(discovery, XC_REPLY_WINDOW_MS, handler, context)) return true;
    }
    return false;
}

static void xc_discovery_query(XcDiscovery* discovery, XcDevice* device) {
    /* Marks the device so that a following 0x02 scan skips it. */
    size_t len = xc_packet_build(
        discovery->request,
        XC_MSG_SELECT,
        XC_CLASS_CONFIRM,
        discovery->counter++,
        device->serial,
        XC_DATA_NONE,
        NULL,
        0);
    xc_discovery_request(discovery, len, xc_discovery_on_ack, device);

    const uint8_t read[] = {0x00, XC_INFO_ADDRESS, 0x00, XC_INFO_LENGTH};
    len = xc_packet_build(
        discovery->request,
        XC_MSG_GET_EEPROM,
        XC_CLASS_REQUEST,
        discovery->counter++,
        device->serial,
        XC_DATA_MEMORY_REQ,
        read,
        sizeof(read));
    xc_discovery_request(discovery, len, xc_discovery_on_info, device);
}

static void xc_discovery_switch(XcDiscovery* discovery, uint32_t destination, bool on) {
    const size_t len = xc_packet_build(
        discovery->request,
        on ? XC_MSG_ON : XC_MSG_OFF,
        XC_CLASS_CONFIRM,
        discovery->counter++,
        destination,
        XC_DATA_NONE,
        NULL,
        0);
    XcDevice fake = {.serial = destination};
    if(xc_discovery_request(discovery, len, xc_discovery_on_ack, &fake)) {
        xc_discovery_set_ok(discovery);
    } else if(discovery->state == XcDiscoveryRunning) {
        xc_discovery_fail(discovery, XcActionNoReply);
    }
}

static void xc_discovery_clear_password(XcDiscovery* discovery, uint32_t destination) {
    const uint8_t data[] = {0x00, 0x1E, 0x00, 0x01, 0x00}; /* addr 0x1E, len 1, value 0x00 */
    const size_t len = xc_packet_build(
        discovery->request,
        XC_MSG_SET_EEPROM,
        XC_CLASS_REQUEST,
        discovery->counter++,
        destination,
        XC_DATA_MEMORY,
        data,
        sizeof(data));
    XcDevice fake = {.serial = destination};
    if(xc_discovery_request(discovery, len, xc_discovery_on_eeprom_write_ack, &fake)) {
        xc_discovery_set_ok(discovery);
    } else if(discovery->state == XcDiscoveryRunning) {
        xc_discovery_fail(discovery, XcActionNoReply);
    }
}

/* Requests `requested` bytes at address and returns how many the device
 * actually sent (1..requested), or 0 on failure/timeout. A device may answer
 * with fewer bytes than requested, e.g. 8 when 16 were asked for. */
static uint8_t xc_discovery_read_chunk(
    XcDiscovery* discovery,
    uint32_t destination,
    uint16_t address,
    uint8_t requested,
    uint8_t* out) {
    const uint8_t read[] = {0x00, (uint8_t)address, (uint8_t)(address >> 8), requested};
    const size_t len = xc_packet_build(
        discovery->request,
        XC_MSG_GET_EEPROM,
        XC_CLASS_REQUEST,
        discovery->counter++,
        destination,
        XC_DATA_MEMORY_REQ,
        read,
        sizeof(read));
    XcMemoryChunk chunk = {.buffer = out, .address = address, .requested = requested, .actual = 0};
    if(!xc_discovery_request(discovery, len, xc_discovery_on_memory, &chunk)) return 0;
    return chunk.actual;
}

static void xc_discovery_dump_eeprom(XcDiscovery* discovery, uint32_t destination) {
    furi_check(discovery->storage);
    storage_simply_mkdir(discovery->storage, EXT_PATH("apps_data"));
    storage_simply_mkdir(discovery->storage, EXT_PATH("apps_data/xcomfort"));
    storage_simply_mkdir(discovery->storage, XC_DUMP_DIR);

    furi_string_printf(discovery->file_name, "sn_%lu.bin", destination);
    FuriString* path = furi_string_alloc_printf(
        "%s/%s", XC_DUMP_DIR, furi_string_get_cstr(discovery->file_name));
    File* file = storage_file_alloc(discovery->storage);
    bool ok = storage_file_open(
        file, furi_string_get_cstr(path), FSAM_WRITE, FSOM_CREATE_ALWAYS);

    uint8_t chunk[XC_EEPROM_CHUNK_MAX];
    uint8_t chunk_size = XC_EEPROM_CHUNK_MAX; /* downgraded below if the device answers short. */
    discovery->progress = 0;
    while(ok && xc_discovery_active(discovery) && discovery->progress < XC_EEPROM_SIZE) {
        const uint32_t remaining = XC_EEPROM_SIZE - discovery->progress;
        const uint8_t want = remaining < chunk_size ? (uint8_t)remaining : chunk_size;
        const uint8_t actual = xc_discovery_read_chunk(
            discovery, destination, (uint16_t)discovery->progress, want, chunk);
        if(actual == 0) {
            xc_discovery_fail(discovery, XcActionNoReply);
            ok = false;
            break;
        }
        if(actual < want) {
            /* This device can't do chunk_size bytes at once - keep using
             * whatever it actually sent for the rest of the dump. */
            chunk_size = actual;
        }
        ok = storage_file_write(file, chunk, actual) == actual;
        discovery->progress += actual;
        discovery->callback(discovery->context); /* lets the GUI show progress */
    }
    storage_file_close(file);
    storage_file_free(file);

    const bool complete = ok && discovery->progress >= XC_EEPROM_SIZE;
    if(complete) {
        xc_discovery_set_ok(discovery);
    } else {
        /* Always drop a truncated file: on a read failure (state is already
         * XcActionNoReply), a write/open failure (state still Running, so set
         * XcActionStorageError here), or the user cancelling (running already
         * false here; leave the state alone, no error to report). */
        storage_simply_remove(discovery->storage, furi_string_get_cstr(path));
        if(discovery->running && discovery->state == XcDiscoveryRunning) {
            xc_discovery_fail(discovery, XcActionStorageError);
        }
    }
    furi_string_free(path);
}

/* Reads `total` bytes starting at address into out, one EEPROM request at a
 * time, with the same chunk-size fallback as Dump EEPROM (prefers 16 bytes,
 * falls back to whatever smaller size the device actually answers with). */
static bool xc_discovery_read_region(
    XcDiscovery* discovery,
    uint32_t destination,
    uint16_t address,
    uint8_t* out,
    uint16_t total) {
    uint8_t chunk_size = XC_EEPROM_CHUNK_MAX;
    uint16_t done = 0;
    while(done < total && xc_discovery_active(discovery)) {
        const uint16_t remaining = (uint16_t)(total - done);
        const uint8_t want = remaining < chunk_size ? (uint8_t)remaining : chunk_size;
        const uint8_t actual = xc_discovery_read_chunk(
            discovery, destination, (uint16_t)(address + done), want, out + done);
        if(actual == 0) return false;
        if(actual < want) chunk_size = actual;
        done += actual;
    }
    return done >= total;
}

/* Copies raw EEPROM bytes into a null-terminated text buffer: stops at the
 * first 0x00 byte if there is one, otherwise uses the whole field. out_size
 * must be raw_len + 1. */
static void xc_text_from_eeprom(char* out, size_t out_size, const uint8_t* raw, size_t raw_len) {
    size_t n = 0;
    while(n < raw_len && n < out_size - 1 && raw[n] != 0x00) {
        out[n] = (char)raw[n];
        n++;
    }
    out[n] = '\0';
}

static void xc_discovery_read_details(XcDiscovery* discovery, uint32_t destination) {
    uint8_t description[XC_DETAILS_DESCRIPTION_LENGTH];
    uint8_t product[XC_DETAILS_PRODUCT_LENGTH];
    const bool ok =
        xc_discovery_read_region(
            discovery,
            destination,
            XC_DETAILS_DESCRIPTION_ADDRESS,
            description,
            XC_DETAILS_DESCRIPTION_LENGTH) &&
        xc_discovery_read_region(
            discovery, destination, XC_DETAILS_PRODUCT_ADDRESS, product, XC_DETAILS_PRODUCT_LENGTH);
    if(!ok) {
        if(discovery->state == XcDiscoveryRunning) xc_discovery_fail(discovery, XcActionNoReply);
        return;
    }
    xc_text_from_eeprom(
        discovery->details_description,
        sizeof(discovery->details_description),
        description,
        XC_DETAILS_DESCRIPTION_LENGTH);
    xc_text_from_eeprom(
        discovery->details_product,
        sizeof(discovery->details_product),
        product,
        XC_DETAILS_PRODUCT_LENGTH);
    xc_discovery_set_ok(discovery);
}

static void xc_discovery_run_action(XcDiscovery* discovery) {
    switch(discovery->action) {
    case XcActionOn:
        xc_discovery_switch(discovery, discovery->action_destination, true);
        break;
    case XcActionOff:
        xc_discovery_switch(discovery, discovery->action_destination, false);
        break;
    case XcActionClearPassword:
        xc_discovery_clear_password(discovery, discovery->action_destination);
        break;
    case XcActionDumpEeprom:
        xc_discovery_dump_eeprom(discovery, discovery->action_destination);
        break;
    case XcActionDetails:
        xc_discovery_read_details(discovery, discovery->action_destination);
        break;
    }
}

static void xc_discovery_run(XcDiscovery* discovery) {
    for(int round = 0; round < XC_MAX_ROUNDS && xc_discovery_active(discovery); round++) {
        const size_t known = discovery->count;
        const uint8_t filter[] = {0x00, round ? XC_SCAN_UNMARKED : XC_SCAN_ALL};
        const size_t len = xc_packet_build(
            discovery->request,
            XC_MSG_ALLIVE,
            XC_CLASS_REQUEST,
            discovery->counter++,
            0,
            XC_DATA_ALLIVE_FILTER,
            filter,
            sizeof(filter));
        if(!xc_discovery_send(discovery, len)) return;
        xc_discovery_listen(discovery, XC_SCAN_WINDOW_MS, xc_discovery_on_scan_reply, NULL);
        if(discovery->count == known) return; /* nobody new */

        for(size_t i = known; i < discovery->count && xc_discovery_active(discovery); i++) {
            xc_discovery_query(discovery, &discovery->devices[i]);
        }
    }
}

static int32_t xc_discovery_thread(void* context) {
    XcDiscovery* discovery = context;
    if(xc_radio_start(discovery->module, discovery->frequency_hz)) {
        if(discovery->is_action) {
            xc_discovery_run_action(discovery);
        } else {
            xc_discovery_run(discovery);
        }
        xc_radio_stop();
    } else {
        discovery->state = XcDiscoveryRadioError;
    }
    if(discovery->state == XcDiscoveryRunning) discovery->state = XcDiscoveryDone;
    discovery->callback(discovery->context);
    return 0;
}

XcDiscovery* xc_discovery_alloc(Storage* storage) {
    XcDiscovery* discovery = malloc(sizeof(XcDiscovery));
    discovery->thread =
        furi_thread_alloc_ex("XcDiscovery", 4096, xc_discovery_thread, discovery);
    discovery->running = false;
    discovery->count = 0;
    discovery->counter = 0;
    discovery->storage = storage;
    discovery->progress = 0;
    return discovery;
}

void xc_discovery_free(XcDiscovery* discovery) {
    furi_check(!discovery->running);
    furi_thread_free(discovery->thread);
    free(discovery);
}

void xc_discovery_start(
    XcDiscovery* discovery,
    XcModule module,
    uint32_t frequency_hz,
    XcDiscoveryCallback callback,
    void* context) {
    furi_check(!discovery->running);
    discovery->module = module;
    discovery->frequency_hz = frequency_hz;
    discovery->callback = callback;
    discovery->context = context;
    discovery->count = 0;
    discovery->is_action = false;
    discovery->state = XcDiscoveryRunning;
    discovery->running = true;
    furi_thread_start(discovery->thread);
}

void xc_discovery_start_action(
    XcDiscovery* discovery,
    XcModule module,
    uint32_t frequency_hz,
    uint32_t destination,
    XcAction action,
    FuriString* file_name,
    XcDiscoveryCallback callback,
    void* context) {
    furi_check(!discovery->running);
    discovery->module = module;
    discovery->frequency_hz = frequency_hz;
    discovery->callback = callback;
    discovery->context = context;
    discovery->is_action = true;
    discovery->action = action;
    discovery->action_destination = destination;
    discovery->file_name = file_name;
    discovery->progress = 0;
    discovery->state = XcDiscoveryRunning;
    discovery->running = true;
    furi_thread_start(discovery->thread);
}

uint32_t xc_discovery_progress(const XcDiscovery* discovery) {
    return discovery->progress;
}

const char* xc_discovery_details_description(const XcDiscovery* discovery) {
    return discovery->details_description;
}

const char* xc_discovery_details_product(const XcDiscovery* discovery) {
    return discovery->details_product;
}

void xc_discovery_stop(XcDiscovery* discovery) {
    if(!discovery->running) return;
    discovery->running = false;
    furi_thread_join(discovery->thread);
}

XcDiscoveryState xc_discovery_state(const XcDiscovery* discovery) {
    return discovery->state;
}

size_t xc_discovery_count(const XcDiscovery* discovery) {
    return discovery->count;
}

const XcDevice* xc_discovery_device(const XcDiscovery* discovery, size_t index) {
    if(index >= discovery->count) return NULL;
    return &discovery->devices[index];
}
