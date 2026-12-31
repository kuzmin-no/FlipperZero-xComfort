#pragma once

#include <stdbool.h>
#include <stdint.h>

const char* xc_device_type_name(uint8_t type);
bool xc_device_type_is_actuator(uint8_t type);
