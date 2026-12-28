# Changes in vscpl2drv-rpi-bh1750

Every change that goes into a release is listed here, newest release first.
Add each change under **Unreleased** when it is made. When a release is
tagged, rename **Unreleased** to the version and date, and start a new
**Unreleased** section above it.

## Unreleased

- Docs: link to the documentation at the top of the README
- vscp library b77097bc: VSCP event dates read from JSON and XML were one month late, and the legacy JSON key `vscpObId` is read
## v2026.12.4-alpha - 2026-12-22

Second alpha: tested with simulated sensors only, not yet on a Raspberry Pi with a real sensor.

- A log file that cannot be opened no longer stops the driver: it is reported and the driver goes on without it. The file sink is only made when file logging is on.
- Debug and trace output now reaches the log sinks when their level asks for it (the logger level no longer holds it back).

## v2026.12.2-alpha - 2026-12-19

First alpha: tested with simulated sensors only, not yet on a Raspberry Pi with a real sensor.

- First version of the driver: reads BH1750 ambient light sensors on Linux I²C buses (Raspberry Pi 32-bit and 64-bit and other Linux computers) through the kernel's i2c-dev interface, and sends the illuminance in lux as VSCP measurement events (CLASS1.MEASUREMENT float, string or normalized, CLASS1.MEASUREMENT32/64, CLASS1.MEASUREZONE, CLASS2.MEASUREMENT_FLOAT or CLASS2.MEASUREMENT_STR).
- Autodetection: both BH1750 addresses (0x23 and 0x5C) on every `/dev/i2c-*` bus are looked at. Sensors can also be listed with their own address, index, zone, subzone and calibration factor and offset.
- Automatic range: the mode and measurement time register are picked by the light, from 0.11 lx per count in the dark to about 120 000 lx in sunlight; or fixed ones are used. One-time measurements: the sensor is powered down between readings.
- A sensor that stops answering is reported with CLASS1.ERROR hardware error.
- JSON configuration, spdlog logging, simulated sensors for tests without hardware.
- CMake build with the VSCP code, spdlog and nlohmann/json fetched by CMake, Debian packages for amd64, arm64 and armhf, and a test with simulated sensors that the CI runs on all three (arm64 and armhf under QEMU).
- docsify manual with a PDF, and a man page.
