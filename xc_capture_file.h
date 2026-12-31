/* Captured packets on the SD card, as Flipper Format text. GUI thread only. */
#pragma once

#include <furi.h>
#include <storage/storage.h>

#include "xc_history.h"

#define XC_CAPTURE_DIR       EXT_PATH("apps_data/xcomfort/captures")
#define XC_CAPTURE_EXTENSION ".xcf"

void xc_capture_make_dir(Storage* storage);
/* Writes all packets to a new file named after the current time. name gets the
 * file name. A partly written file is removed. */
bool xc_capture_save(Storage* storage, const XcHistory* history, FuriString* name);
/* Replaces the history with the packets in the file. Packets with a wrong
 * length or CRC are skipped. Returns false if none could be read. */
bool xc_capture_load(Storage* storage, const char* path, XcHistory* history);
