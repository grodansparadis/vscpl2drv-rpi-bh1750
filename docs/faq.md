# FAQ

## The driver does not start: "No BH1750 found"

* Check that I²C is on: `ls /dev/i2c-*` must list devices (see [Install the driver](./install.md#turn-on-i2c)).
* Check the wiring, and that the board has power. `i2cdetect -y 1` (package i2c-tools) must show `23` (or `5c` with ADDR high).
* Run the driver with `"debug" : true` and `"console-log-level" : "debug"`: the log tells which buses were looked at.
* List the sensor in `sensors`: a listed sensor is used even if it does not answer at start.

## "Failed to open /dev/i2c-1: Permission denied"

The user that runs the driver is not in the **i2c** group:

```bash
sudo usermod -aG i2c vscp
```

Then restart the daemon (or log in again).

## "Failed to select address 0x23 on /dev/i2c-1: Device or resource busy"

A kernel driver has the sensor (`dtoverlay=i2c-sensor,bh1750` in */boot/firmware/config.txt*). Remove the overlay and reboot.

## The readings are lower than a lux meter's

The sensor sees less light than the meter: through a window, a cover, at another angle, or in the shadow of its housing. Set `factor` to the meter's reading divided by the driver's. The BH1750's own sensitivity can also differ by up to 20 % from the typical value the driver uses.

## The log says "too much light"

With `auto-range` off, the light is more than the fixed mode and MTreg can count. Use a smaller `mtreg`, or turn `auto-range` on. With it on, it only happens above about 121 000 lx.

## Can I use two BH1750 on one bus?

Yes, with the ADDR pin of one low (0x23) and of the other high (0x5C). More sensors need more buses (see [Turn on I²C](./install.md#turn-on-i2c)), or an I²C multiplexer.

## Another chip on the bus was taken for a BH1750

The BH1750 has no id, so autodetection takes any device at 0x23 or 0x5C that behaves like one. List the buses with BH1750s in `autodetect-devices`, or turn `autodetect` off and list the sensors in `sensors`.

## Is the BH1750 still made?

Distributors list the BH1750FVI chip as no longer manufactured, but boards with it (GY-302 and others) are still sold widely.

## Does it work on other computers than the Raspberry Pi?

Yes, on any Linux computer with I²C and the i2c-dev driver, such as BeagleBone, Orange Pi or Rock Pi boards. The driver only uses */dev/i2c-N*.

## Where do I find the VSCP level II driver API specification?

[Here](https://grodansparadis.github.io/vscp-doc-spec/#/./vscp_driver_interfaces).

## Which license is used?

The driver code is released under the MIT license. The documentation is licensed under Creative Commons BY 4.0.

[filename](./bottom-copyright.md ':include')
