#include "xc_settings.h"

#include <storage/storage.h>
#include <toolbox/saved_struct.h>

#define XC_SETTINGS_PATH    APP_DATA_PATH("settings.bin")
#define XC_SETTINGS_MAGIC   0x58
#define XC_SETTINGS_VERSION 2

static bool xc_settings_valid(const XcSettings* settings) {
    if(settings->module >= XC_MODULE_COUNT) return false;
    for(size_t i = 0; i < XC_MODULE_COUNT; i++) {
        if(settings->calibration[i] < -XC_CALIBRATION_MAX_STEPS ||
           settings->calibration[i] > XC_CALIBRATION_MAX_STEPS) {
            return false;
        }
    }
    return true;
}

void xc_settings_load(XcSettings* settings) {
    if(!saved_struct_load(
           XC_SETTINGS_PATH,
           settings,
           sizeof(XcSettings),
           XC_SETTINGS_MAGIC,
           XC_SETTINGS_VERSION) ||
       !xc_settings_valid(settings)) {
        memset(settings, 0, sizeof(XcSettings)); /* internal, no calibration */
    }
}

bool xc_settings_save(const XcSettings* settings) {
    return saved_struct_save(
        XC_SETTINGS_PATH,
        settings,
        sizeof(XcSettings),
        XC_SETTINGS_MAGIC,
        XC_SETTINGS_VERSION);
}

uint32_t xc_settings_frequency(const XcSettings* settings, XcModule module) {
    return (uint32_t)((int32_t)XC_FREQUENCY_HZ +
                      settings->calibration[module] * XC_CALIBRATION_STEP_HZ);
}
