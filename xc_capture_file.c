#include "xc_capture_file.h"

#include <furi_hal.h>
#include <flipper_format/flipper_format.h>

#define XC_FILE_TYPE    "xComfort capture"
#define XC_FILE_VERSION 1

void xc_capture_make_dir(Storage* storage) {
    storage_simply_mkdir(storage, EXT_PATH("apps_data"));
    storage_simply_mkdir(storage, EXT_PATH("apps_data/xcomfort"));
    storage_simply_mkdir(storage, XC_CAPTURE_DIR);
}

bool xc_capture_save(Storage* storage, const XcHistory* history, FuriString* name) {
    DateTime now;
    furi_hal_rtc_get_datetime(&now);
    furi_string_printf(
        name,
        "xc_%04u%02u%02u_%02u%02u%02u" XC_CAPTURE_EXTENSION,
        now.year,
        now.month,
        now.day,
        now.hour,
        now.minute,
        now.second);

    xc_capture_make_dir(storage);
    FuriString* path =
        furi_string_alloc_printf("%s/%s", XC_CAPTURE_DIR, furi_string_get_cstr(name));
    FlipperFormat* file = flipper_format_file_alloc(storage);

    const bool opened = flipper_format_file_open_new(file, furi_string_get_cstr(path));
    bool ok = opened && flipper_format_write_header_cstr(file, XC_FILE_TYPE, XC_FILE_VERSION);
    for(size_t i = 0; ok && i < history->count; i++) {
        const XcFrame* frame = xc_history_get(history, i);
        const int32_t rssi = (int32_t)frame->rssi;
        ok = flipper_format_write_int32(file, "Rssi", &rssi, 1) &&
             flipper_format_write_hex(file, "Data", frame->data, frame->len);
    }

    flipper_format_free(file);
    if(opened && !ok) storage_simply_remove(storage, furi_string_get_cstr(path));
    furi_string_free(path);
    return ok;
}

bool xc_capture_load(Storage* storage, const char* path, XcHistory* history) {
    xc_history_reset(history);

    FlipperFormat* file = flipper_format_file_alloc(storage);
    FuriString* type = furi_string_alloc();
    uint32_t version = 0;

    if(flipper_format_file_open_existing(file, path) &&
       flipper_format_read_header(file, type, &version) &&
       furi_string_equal_str(type, XC_FILE_TYPE) && version == XC_FILE_VERSION) {
        int32_t rssi;
        while(flipper_format_read_int32(file, "Rssi", &rssi, 1)) {
            XcFrame frame;
            uint32_t len = 0;
            if(!flipper_format_get_value_count(file, "Data", &len)) break;
            if(len < XC_FRAME_MIN || len > XC_FRAME_MAX) continue;
            if(!flipper_format_read_hex(file, "Data", frame.data, len)) break;
            frame.len = (uint8_t)len;
            frame.crc_ok = xc_frame_crc_ok(frame.data, len);
            frame.rssi = (float)rssi;
            if(frame.crc_ok) xc_history_add(history, &frame);
        }
    }

    furi_string_free(type);
    flipper_format_free(file);
    history->index = 0;
    return history->count > 0;
}
