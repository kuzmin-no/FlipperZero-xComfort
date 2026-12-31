# xComfort Tools

## Overview

Eaton xComfort is a wireless smart home automation system designed for integration into electrical installations, providing control over lighting, heating, shading, energy management, and safety systems. It uses a proprietary radio protocol operating at 868.3 MHz (Europe) with FSK modulation.

xComfort Tools allows you to sniff radio traffic, discover nearby devices, and perform basic device management operations.

## Limitations of the Internal CC1101 Module

The internal CC1101 module in Flipper Zero is optimized for 433 MHz. It may still be able to receive xComfort radio traffic at short distances, provided your configured region allows operation at this frequency.

However, it cannot reliably transmit radio frames at 868.3 MHz, if at all. For reliable transmission, you will need an external CC1101 module designed for 868 MHz, along with a suitable antenna.

## Connecting an External 868 MHz CC1101 Module

The following table shows the standard pinout for connecting an external CC1101 module to Flipper Zero.

| Flipper Zero | CC1101 |
|--------------|--------|
| 2            | MOSI   |
| 3            | MISO   |
| 4            | CS     |
| 5            | SCK    |
| 6            | GDO0   |
| 9            | VCC    |
| 11           | GND    |

## Frequency Calibration

Both internal and external CC1101 modules may require manual frequency calibration, which can be performed under **Radio Settings**.

To calibrate the frequency:

1. Select **Freq calib.** in **Radio Settings**.
2. Use an xComfort push-button, rocker switch, or any other device capable of generating radio frames on demand.
3. Determine the lower and upper frequency limits at which the CC1101 module can successfully receive radio frames.
4. Set the calibration frequency to the midpoint between these two limits.

Note that the internal and external CC1101 modules will require different **Freq calib.** values.

### Calibration Using an SDR or Spectrum Analyzer

If you have an SDR (such as HackRF One or RTL-SDR) or a spectrum analyzer, you can use it to verify the transmitted frequency.

Press **OK** while **Freq calib.** is selected to start continuous radio transmission. You can then monitor the signal using your SDR or spectrum analyzer and adjust the frequency accordingly.

**Warning:** Continuous transmission may interfere with or jam nearby xComfort devices within range of your CC1101 module. Use this feature with caution and stop transmission as soon as calibration is complete.

## Functionality

**Discover**

The **Discover** option attempts to identify nearby xComfort devices and retrieve information such as:

- Serial number
- Device type
- Software and hardware versions
- Other device-specific details

Once a device has been discovered, the following operations are available:

- **Manage**: Control supported actuator devices using On/Off commands.
- **Dump EEPROM**: Attempt to read the first 8,192 bytes of the device's EEPROM and save the data to a file on the SD card.
- **Clear password**: Remove the existing password from the device.

**Sniffer**

The **Sniffer** option allows you to:

- Capture xComfort radio traffic.
- Save captured frames to a text file on the SD card.
- Replay a selected radio frame by pressing and holding the **OK** button.

**Saved**

The **Saved** option allows you to open previously captured traffic files stored on the SD card.