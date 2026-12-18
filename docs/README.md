# vscpl2drv-rpi-bh1750

<img src="images/logo_100.png" alt="VSCP logo" width="100">

**vscpl2drv-rpi-bh1750** is a VSCP Level II driver that reads ROHM BH1750 (BH1750FVI) ambient light sensors on the I²C bus and sends the illuminance in lux as VSCP measurement events.

* Raspberry Pi with 32-bit (armhf) or 64-bit (arm64) Raspberry Pi OS, and any other Linux computer with I²C.
* Uses the kernel's i2c-dev interface: no wiringPi, pigpio or other library, and no root rights.
* Finds the sensors by itself, at both of the BH1750's addresses (0x23 and 0x5C) on every I²C bus.
* Picks the mode and measurement time that fit the light, from 0.11 lx per count in the dark to about 120 000 lx in sunlight.
* One-time measurements: the sensor is powered down between the readings.
* Reports at the interval you set.
* Any measurement class: CLASS1.MEASUREMENT (float, string or normalized integer), CLASS1.MEASUREMENT32/64, CLASS1.MEASUREZONE, CLASS2.MEASUREMENT_FLOAT or CLASS2.MEASUREMENT_STR.
* Sensor index, zone and subzone, and a calibration factor and offset, per sensor.
* A sensor that stops answering is reported with CLASS1.ERROR.

The driver is loaded by the [VSCP daemon](https://github.com/grodansparadis/vscp), [VSCP Works](https://github.com/grodansparadis/vscp-works-qt) or any other program that uses the [VSCP Level II driver API](https://grodansparadis.github.io/vscp-doc-spec/#/./vscp_driver_interfaces).

* Driver version: ${/var/driver-name} ${/var/document-version}
* Document created: ${/var/creation-time}
* Source code: [GitHub](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750)
* Manual as PDF: [vscpl2drv-rpi-bh1750.pdf](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/releases/download/docs-latest/vscpl2drv-rpi-bh1750.pdf)

## The BH1750

The ROHM BH1750FVI is a 16-bit ambient light sensor with a spectral response close to the human eye's. It is read over I²C at address 0x23 or 0x5C, chosen with its ADDR pin, so two can share a bus. It has three measurement modes (high resolution, 1 lx per count; high resolution 2, 0.5 lx; low resolution, 4 lx and faster) and a measurement time register (MTreg, 31 to 254) that scales the count: a larger MTreg measures longer and counts more. The driver changes them by itself as the light changes (see [Automatic range](./using.md#automatic-range)). Boards with the sensor, a regulator and pull-up resistors (often called GY-302) are cheap and easy to find.

[filename](./bottom-copyright.md ':include')
