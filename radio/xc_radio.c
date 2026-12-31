#include "xc_radio.h"
#include "xc_preset.h"
#include "../protocol/xc_protocol.h"

#include <furi.h>
#include <furi_hal.h>
#include <lib/subghz/devices/devices.h>
#include <power/power_service/power.h>

#define TAG "XcRadio"

#define CC1101_READ_BURST 0xC0
#define CC1101_RXBYTES    0x3B
#define CC1101_MARCSTATE  0x35
#define CC1101_VERSION    0x31
#define XC_DEVICE_INTERNAL "cc1101_int"
#define XC_DEVICE_EXTERNAL "cc1101_ext"
#define CC1101_FIFO       0x3F
#define XC_SPI_TIMEOUT    100
#define CC1101_PKTLEN     0x06
#define CC1101_TXBYTES    0x3A
#define CC1101_WRITE_BURST 0x40
#define XC_FIFO_SIZE      64u
#define XC_STATE_TX       0x13
#define XC_STATE_TX_END   0x14
/* about 0.83 ms per byte on air */
#define XC_TX_MARGIN_MS   100

static const SubGhzDevice* xc_device; /* NULL while stopped */
static const FuriHalSpiBusHandle* xc_spi = &furi_hal_spi_bus_handle_subghz;
static bool xc_external;
static bool xc_otg_enabled_here;

/* 5 V on the GPIO header, needed by some external modules. */
static void xc_radio_power_on(void) {
    if(furi_hal_power_is_otg_enabled()) return;
    Power* power = furi_record_open(RECORD_POWER);
    power_enable_otg(power, true);
    furi_record_close(RECORD_POWER);
    xc_otg_enabled_here = true;
    furi_delay_ms(50);
}

/* Leaves 5 V on if something else had enabled it. */
static void xc_radio_power_off(void) {
    if(!xc_otg_enabled_here) return;
    Power* power = furi_record_open(RECORD_POWER);
    power_enable_otg(power, false);
    furi_record_close(RECORD_POWER);
    xc_otg_enabled_here = false;
}

/* Status registers must be read with the burst bit set. */
static uint8_t xc_radio_read_register(uint8_t address) {
    uint8_t tx[2] = {(uint8_t)(address | CC1101_READ_BURST), 0};
    uint8_t rx[2] = {0};
    furi_hal_spi_acquire(xc_spi);
    furi_hal_spi_bus_trx(xc_spi, tx, rx, sizeof(tx), XC_SPI_TIMEOUT);
    furi_hal_spi_release(xc_spi);
    return rx[1];
}

#ifdef FURI_DEBUG
static void xc_radio_log_registers(void) {
    for(size_t i = 0; xc_preset[i]; i += 2) {
        /* Configuration registers: 0x80 read bit, burst bit is harmless. */
        uint8_t value = xc_radio_read_register(xc_preset[i]);
        FURI_LOG_D(
            TAG, "Reg %02X = %02X (set %02X)", xc_preset[i], value, xc_preset[i + 1]);
    }
    FURI_LOG_D(TAG, "MARCSTATE %02X (RX is 0D)", xc_radio_read_register(CC1101_MARCSTATE));
}
#endif

static void xc_radio_listen(void) {
    subghz_devices_flush_rx(xc_device);
    subghz_devices_set_rx(xc_device);
}

void xc_radio_init(void) {
    subghz_devices_init();
}

void xc_radio_deinit(void) {
    xc_radio_stop();
    subghz_devices_deinit();
}

bool xc_radio_external_connected(void) {
    furi_check(!xc_device);
    xc_radio_power_on();
    const SubGhzDevice* device = subghz_devices_get_by_name(XC_DEVICE_EXTERNAL);
    bool connected = device && subghz_devices_is_connect(device);
    xc_radio_power_off();
    return connected;
}

bool xc_radio_start(XcModule module, uint32_t frequency_hz) {
    furi_check(!xc_device);
    xc_external = module == XcModuleExternal;
    const SubGhzDevice* device =
        subghz_devices_get_by_name(xc_external ? XC_DEVICE_EXTERNAL : XC_DEVICE_INTERNAL);
    if(!device) return false;

    if(xc_external) {
        xc_radio_power_on();
        /* begin runs the driver's self test, which also needs GDO0 wired. */
        if(!subghz_devices_begin(device)) {
            subghz_devices_end(device);
            xc_radio_power_off();
            return false;
        }
        xc_spi = &furi_hal_spi_bus_handle_external;
    } else {
        /* The internal driver has no begin step. */
        subghz_devices_begin(device);
        xc_spi = &furi_hal_spi_bus_handle_subghz;
    }
    xc_device = device;

    subghz_devices_reset(device);
    subghz_devices_load_preset(device, FuriHalSubGhzPresetCustom, (uint8_t*)xc_preset);
    uint32_t real = subghz_devices_set_frequency(device, frequency_hz);
    xc_radio_listen();

    FURI_LOG_I(TAG, "%s: listening on %lu Hz", subghz_devices_get_name(device), real);
#ifdef FURI_DEBUG
    xc_radio_log_registers();
#endif
    return true;
}

bool xc_radio_present(void) {
    if(!xc_device) return false;
    if(!xc_external) return true;
    for(int i = 0; i < 3; i++) {
        uint8_t version = xc_radio_read_register(CC1101_VERSION);
        if(version != 0x00 && version != 0xFF) return true;
    }
    return false;
}

void xc_radio_stop(void) {
    if(!xc_device) return;
    /* The driver crashes if a missing chip does not reach idle. */
    if(xc_radio_present()) {
        subghz_devices_idle(xc_device);
        subghz_devices_sleep(xc_device);
    }
    subghz_devices_end(xc_device);
    xc_device = NULL;
    if(xc_external) xc_radio_power_off();
}

uint8_t xc_radio_rx_count(bool* overflow) {
    /* CC1101 errata: repeat until two reads agree. */
    uint8_t previous = xc_radio_read_register(CC1101_RXBYTES);
    for(int i = 0; i < 4; i++) {
        uint8_t current = xc_radio_read_register(CC1101_RXBYTES);
        if(current == previous) break;
        previous = current;
    }
    *overflow = (previous & 0x80) != 0;
    return previous & 0x7F;
}

void xc_radio_read(uint8_t* data, uint8_t count) {
    const uint8_t address = CC1101_FIFO | CC1101_READ_BURST;
    furi_hal_spi_acquire(xc_spi);
    furi_hal_spi_bus_tx(xc_spi, &address, 1, XC_SPI_TIMEOUT);
    furi_hal_spi_bus_rx(xc_spi, data, count, XC_SPI_TIMEOUT);
    furi_hal_spi_release(xc_spi);
}

float xc_radio_rssi(void) {
    return subghz_devices_get_rssi(xc_device);
}

void xc_radio_restart_rx(void) {
    if(!xc_radio_present()) return;
    subghz_devices_idle(xc_device);
    xc_radio_listen();
}

static void xc_radio_write_register(uint8_t address, uint8_t value) {
    const uint8_t tx[2] = {address, value};
    furi_hal_spi_acquire(xc_spi);
    furi_hal_spi_bus_tx(xc_spi, tx, sizeof(tx), XC_SPI_TIMEOUT);
    furi_hal_spi_release(xc_spi);
}

static void xc_radio_write_fifo(const uint8_t* data, size_t count) {
    const uint8_t address = CC1101_FIFO | CC1101_WRITE_BURST;
    furi_hal_spi_acquire(xc_spi);
    furi_hal_spi_bus_tx(xc_spi, &address, 1, XC_SPI_TIMEOUT);
    furi_hal_spi_bus_tx(xc_spi, data, count, XC_SPI_TIMEOUT);
    furi_hal_spi_release(xc_spi);
}

/* Same errata as RXBYTES: repeat until two reads agree. */
static uint8_t xc_radio_tx_bytes(void) {
    uint8_t previous = xc_radio_read_register(CC1101_TXBYTES);
    for(int i = 0; i < 4; i++) {
        uint8_t current = xc_radio_read_register(CC1101_TXBYTES);
        if(current == previous) break;
        previous = current;
    }
    return previous;
}

XcTxResult xc_radio_send(const uint8_t* data, size_t len) {
    furi_check(data);
    furi_check(len > 0 && len <= XC_FRAME_MAX);

    if(!xc_radio_present()) return XcTxFailed;

    uint8_t air[XC_FRAME_MAX];
    memcpy(air, data, len);
    xc_bit_transform(air, len);

    subghz_devices_idle(xc_device);
    subghz_devices_flush_tx(xc_device);
    xc_radio_write_register(CC1101_PKTLEN, (uint8_t)len);

    size_t sent = len < XC_FIFO_SIZE ? len : XC_FIFO_SIZE;
    xc_radio_write_fifo(air, sent);

    XcTxResult result = XcTxNotAllowed;
    furi_hal_power_suppress_charge_enter();
    if(subghz_devices_set_tx(xc_device)) {
        result = XcTxFailed;
        const uint32_t started = furi_get_tick();
        const uint32_t timeout = furi_ms_to_ticks(len + XC_TX_MARGIN_MS);
        while(furi_get_tick() - started < timeout) {
            uint8_t fifo = xc_radio_tx_bytes();
            if(fifo & 0x80) break; /* underflow */
            if(sent < len) {
                /* Frames longer than the FIFO are topped up while sending. */
                size_t chunk = XC_FIFO_SIZE - (fifo & 0x7F);
                if(chunk > len - sent) chunk = len - sent;
                if(chunk) {
                    xc_radio_write_fifo(&air[sent], chunk);
                    sent += chunk;
                }
            } else {
                uint8_t state = xc_radio_read_register(CC1101_MARCSTATE) & 0x1F;
                if((fifo & 0x7F) == 0 && state != XC_STATE_TX && state != XC_STATE_TX_END) {
                    result = XcTxOk;
                    break;
                }
            }
            furi_delay_ms(1);
        }
    }
    furi_hal_power_suppress_charge_exit();

    if(!xc_radio_present()) return XcTxFailed;
    subghz_devices_idle(xc_device);
    subghz_devices_flush_tx(xc_device);
    xc_radio_write_register(CC1101_PKTLEN, 0xFF); /* back to receive length */
    return result;
}
