#include "xc_device_types.h"

#include <stddef.h>

typedef struct {
    uint8_t type;
    bool actuator;
    const char* name;
} XcDeviceType;

static const XcDeviceType xc_device_types[] = {
    {1, false, "Single pushbutton (CTAA-01/xx)"},
    {2, false, "Double pushbutton (CTAA-02/xx)"},
    {3, false, "Quad pushbutton (CTAA-04/xx)"},
    {5, false, "Room Controller (with Switch) (CRCA-00/01..04)"},
    {16, true, "Switching Actuator (CSAx-01/xx)"},
    {17, true, "Dimming Actuator (CDAx-01/xx)"},
    {18, true, "Shutter Actuator (CJAU-01/01)"},
    {19, false, "Binary Input, 230V (CBEU-02/01)"},
    {20, false, "Binary Input, Battery (CBEU-02/02)"},
    {21, false, "Remote Control 12 channel (old design) (CHSZ-12/01)"},
    {22, false, "Home-Manager (CHMU-00/xx)"},
    {23, false, "Temperature Input (CTEU-02/xx)"},
    {24, false, "Analog Input (CAEE-02/xx)"},
    {25, true, "Analog Actuator (CAAE-01/xx)"},
    {26, false, "Room-Manager (CRMA-00/xx)"},
    {27, true, "Shutter Actuator with Security (CJAU-01/02)"},
    {28, false, "Communication Interface (CKOZ-00/03)"},
    {29, false, "Motion Detector (CBMA-02/xx)"},
    {48, false, "Remote Control 2 channel small (CHSZ-02/02)"},
    {49, false, "Remote Control 12 channel (CHSZ-12/03)"},
    {50, false, "Remote Control 12 channel with display (CHSZ-12/04)"},
    {51, false, "Room Controller with Switch/Humidity (CRCA-00/05)"},
    {52, false, "Router (no communication possible, just ignore it) (CROU-00/01)"},
    {53, false, "Impulse Input (CIZE-02/01)"},
    {54, false, "EMS (CEMx-01/01)"},
    {55, true, "E-Radiator Actuator (CHAZ-01/xx)"},
    {56, false, "Remote Control Alarm Pushbutton (CHSZ-01/05)"},
    {57, false, "BOSCOS (Bed/Chair Occupancy Sensor) (CKOZ-02/08)"},
    {62, false, "MEP (CKOZ-00/09)"},
    {65, false, "HRV (CHVZ-01/03)"},
    {67, false, "Room-Manager (new firmware) (CRMA-00/xx)"},
    {68, false, "Rosetta sensor"},
    {70, false, "Ethernet CI (CCIA-03/01)"},
    {71, true, "Multi Channel Heating Actuator (CHAZ-01/12)"},
    {72, false, "Communication Interface USB (CKOZ-00/14)"},
    {73, false, "Configuration Interface USB (CKOZ-00/13)"},
    {74, true, "Switching Actuator New Generation (CSAU-01/01-1xxx)"},
    {75, false, "Router New Generation (CROU-01/01-Sx)"},
    {76, false, "Door/window sensor (CDWA-01/3x)"},
    {77, true, "Dimming Actuator New Generation (CDAx-01/xx)"},
    {78, false, "Room Controller Touch (CRCA-00/xx)"},
    {81, true, "Heating actuator (CHAx-01/xx)"},
    {83, false, "xComfort Bridge"},
    {86, true, "Shutter Actuator (CJAU-01/04)"},
};

static const XcDeviceType* xc_device_type_find(uint8_t type) {
    for(size_t i = 0; i < sizeof(xc_device_types) / sizeof(xc_device_types[0]); i++) {
        if(xc_device_types[i].type == type) return &xc_device_types[i];
    }
    return NULL;
}

const char* xc_device_type_name(uint8_t type) {
    const XcDeviceType* entry = xc_device_type_find(type);
    return entry ? entry->name : "Unknown device type";
}

bool xc_device_type_is_actuator(uint8_t type) {
    const XcDeviceType* entry = xc_device_type_find(type);
    return entry && entry->actuator;
}
