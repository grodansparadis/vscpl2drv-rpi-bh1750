# vscpl2drv-rpi-bh1750

![License](https://img.shields.io/badge/license-MIT-blue.svg)
[![Linux](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/actions/workflows/build-linux.yml/badge.svg?branch=main)](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/actions/workflows/build-linux.yml?query=branch%3Amain+is%3Asuccess)
[![Raspberry Pi arm64](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/actions/workflows/build-raspberry-pi-arm64.yml/badge.svg?branch=main)](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/actions/workflows/build-raspberry-pi-arm64.yml?query=branch%3Amain+is%3Asuccess)
[![Raspberry Pi armhf](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/actions/workflows/build-raspberry-pi-armhf.yml/badge.svg?branch=main)](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/actions/workflows/build-raspberry-pi-armhf.yml?query=branch%3Amain+is%3Asuccess)
[![Project Status: Active](https://www.repostatus.org/badges/latest/active.svg)](https://www.repostatus.org/#active)

<img src="./logo.png" width="100">

**Documentation:** <https://grodansparadis.github.io/vscpl2drv-rpi-bh1750/>

  * **Available for**: Linux (Raspberry Pi 32-bit and 64-bit, and other Linux computers with I²C)
  * **Driver**: libvscpl2drv-rpi-bh1750.so

## Introduction

A VSCP Level II driver that reads ROHM BH1750 (BH1750FVI, GY-302 boards) ambient light sensors on the I²C bus and sends the illuminance in lux as VSCP measurement events.

* **Autodetection**: both BH1750 addresses (0x23 and 0x5C) on every `/dev/i2c-*` bus are looked at. Sensors can also be listed with their own address, index, zone, subzone and calibration factor and offset.
* **Automatic range**: the mode and measurement time register are picked by the light, from 0.11 lx per count in the dark to about 120 000 lx in sunlight; or fixed ones are used. One-time measurements: the sensor is powered down between readings.
* **Any measurement class**: CLASS1.MEASUREMENT (float, string or normalized), CLASS1.MEASUREMENT32/64, CLASS1.MEASUREZONE, CLASS2.MEASUREMENT_FLOAT or CLASS2.MEASUREMENT_STR, illuminance (type 25) in lux.
* **Errors**: a sensor that stops answering is reported with CLASS1.ERROR.
* **No libraries**: the kernel's i2c-dev interface is used directly (no wiringPi or pigpio), and no root rights are needed, only the `i2c` group.
* `"device" : "simulate:250"` gives a sensor in memory, to try the driver without hardware.

The driver has been tested with simulated sensors only, not yet with a real BH1750.

## Documentation

The manual is at <https://grodansparadis.github.io/vscpl2drv-rpi-bh1750> and [as a PDF](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/releases/download/docs-latest/vscpl2drv-rpi-bh1750.pdf). The sources are in the [docs](./docs) folder.

## Install

Install with apt from the VSCP apt repository, <https://apt.vscp.org> (see [Install the driver](https://grodansparadis.github.io/vscpl2drv-rpi-bh1750/#/./install)), or download the Debian package for your computer (arm64 for 64-bit Raspberry Pi OS, armhf for 32-bit, amd64 for a PC) from the [releases](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/releases) and install it with `sudo apt install ./vscpl2drv-rpi-bh1750_x.y.z_arm64.deb`. Turn on I²C with `raspi-config`.

## Build

```bash
sudo apt install build-essential cmake libssl-dev libexpat1-dev pandoc
./build-unix.sh
```

Everything else is fetched by CMake. `ctest --test-dir build` runs the tests. See [docs/build.md](./docs/build.md), which also shows how to cross-compile for the Raspberry Pi.

## Other sources of information

 * The VSCP site - https://www.vscp.org
 * The VSCP document site - https://docs.vscp.org/
 * VSCP discussions - https://github.com/grodansparadis/vscp/discussions

## License

The driver code is released under the [MIT license](./LICENSE). The documentation is licensed under Creative Commons BY 4.0.
