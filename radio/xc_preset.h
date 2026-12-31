/* Register values from the Pico driver (cc1101.c), for load_custom_preset:
 * address/value pairs, 00 00, then 8 PATABLE bytes (first one is TX power).
 * IOCFG2 is left out on purpose: Flipper uses it to switch the antenna path. */
#pragma once

#include <stdint.h>

static const uint8_t xc_preset[] = {
    0x02, 0x06, /* IOCFG0 */
    0x03, 0x07, /* FIFOTHR */
    0x04, 0xAA, /* SYNC1 */
    0x05, 0xAB, /* SYNC0 */
    0x06, 0xFF, /* PKTLEN */
    0x07, 0x04, /* PKTCTRL1: append status, xc_worker needs it */
    0x08, 0x00, /* PKTCTRL0: fixed length, no CRC */
    0x0B, 0x06, /* FSCTRL1 */
    0x0C, 0x00, /* FSCTRL0 */
    0x10, 0xA9, /* MDMCFG4 */
    0x11, 0x83, /* MDMCFG3 */
    0x12, 0x0A, /* MDMCFG2: 2-FSK, Manchester, 16/16 sync */
    0x13, 0x02, /* MDMCFG1 */
    0x14, 0xF8, /* MDMCFG0 */
    0x15, 0x42, /* DEVIATN */
    0x17, 0x3F, /* MCSM1 */
    0x18, 0x18, /* MCSM0 */
    0x19, 0x16, /* FOCCFG */
    0x1A, 0x6C, /* BSCFG */
    0x1B, 0x43, /* AGCCTRL2 */
    0x1C, 0x50, /* AGCCTRL1 */
    0x1D, 0x91, /* AGCCTRL0 */
    0x21, 0x56, /* FREND1 */
    0x22, 0x10, /* FREND0 */
    0x23, 0xE9, /* FSCAL3 */
    0x24, 0x2A, /* FSCAL2 */
    0x25, 0x00, /* FSCAL1 */
    0x26, 0x1F, /* FSCAL0 */
    0x00, 0x00, /* end of registers */
    0xC0, 0, 0, 0, 0, 0, 0, 0, /* PATABLE: about +10 dBm at 868 MHz */
};
