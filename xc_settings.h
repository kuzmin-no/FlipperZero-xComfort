/* Settings kept on the SD card. GUI thread only. */
#pragma once

#include "radio/xc_radio.h"

#define XC_MODULE_COUNT          2
#define XC_CALIBRATION_STEP_HZ   10000
#define XC_CALIBRATION_MAX_STEPS 20 /* +/- 0.20 MHz */

typedef struct {
    uint8_t module; /* XcModule */
    int8_t calibration[XC_MODULE_COUNT]; /* steps, indexed by XcModule */
} XcSettings;

/* Falls back to the defaults if there is no valid file. */
void xc_settings_load(XcSettings* settings);
bool xc_settings_save(const XcSettings* settings);
/* Calibrated frequency of a module. */
uint32_t xc_settings_frequency(const XcSettings* settings, XcModule module);
