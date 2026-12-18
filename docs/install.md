# Install the driver

## Install with apt

Released packages (`vscpl2drv-rpi-bh1750`) are served by the signed VSCP apt repository
[apt.vscp.org](https://apt.vscp.org), for Debian and Raspberry Pi OS (bullseye, bookworm and trixie) and Ubuntu (jammy and noble).
Add the repository once:

```bash
curl -fsSL https://apt.vscp.org/vscp-archive-keyring.gpg \
  | sudo tee /usr/share/keyrings/vscp-archive-keyring.gpg >/dev/null
. /etc/os-release
echo "deb [signed-by=/usr/share/keyrings/vscp-archive-keyring.gpg] https://apt.vscp.org/ $VERSION_CODENAME main" \
  | sudo tee /etc/apt/sources.list.d/vscp.list
sudo apt update
```

then install with

```bash
sudo apt install vscpl2drv-rpi-bh1750
```

and `sudo apt upgrade` brings new releases. Not every release is built for
every distribution and architecture: if apt does not find the package or the
newest version, take it from the
[releases page](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/releases). See the
[VSCP apt repository](https://github.com/grodansparadis/vscp/wiki/VSCP-apt-repository) wiki page for more.

## Debian package

Download the package for your computer from the [releases](https://github.com/grodansparadis/vscpl2drv-rpi-bh1750/releases):

| Computer | Package |
|----------|---------|
| Raspberry Pi with 64-bit Raspberry Pi OS (Pi 3, 4, 5, Zero 2 W) | `vscpl2drv-rpi-bh1750_x.y.z_arm64.deb` |
| Raspberry Pi with 32-bit Raspberry Pi OS (all models) | `vscpl2drv-rpi-bh1750_x.y.z_armhf.deb` |
| Other Linux PC (x86-64) | `vscpl2drv-rpi-bh1750_x.y.z_amd64.deb` |

`uname -m` tells which one: `aarch64` is arm64, `armv7l` or `armv6l` is armhf, `x86_64` is amd64. The armhf package is built for ARMv7; build from source on a Pi 1 or Pi Zero (ARMv6).

```bash
sudo apt install ./vscpl2drv-rpi-bh1750_x.y.z_arm64.deb
```

The driver is installed to */var/lib/vscp/drivers/level2/libvscpl2drv-rpi-bh1750.so* and a sample configuration file to */usr/local/share/vscpl2drv-rpi-bh1750/bh1750.json*.

## Turn on I²C

On a Raspberry Pi, turn on I²C with `sudo raspi-config` (*Interface Options*, *I2C*), or add this line to */boot/firmware/config.txt* (*/boot/config.txt* on older systems) and reboot:

```
dtparam=i2c_arm=on
```

Then `/dev/i2c-1` (pins 3 and 5) is there. With the i2c-tools package you can see the sensor at address 23 (or 5c):

```bash
sudo apt install i2c-tools
i2cdetect -y 1
```

The BH1750 has two addresses, set by its ADDR pin: 0x23 with ADDR low (or not connected on most boards) and 0x5C with ADDR high. So one bus takes two sensors. More sensors need more buses: on a Pi 4 or 5, `dtoverlay=i2c3`, `i2c4` and so on add buses on other pins, and `dtoverlay=i2c-gpio` makes one on any two pins. See */boot/firmware/overlays/README*. An I²C multiplexer such as the TCA9548A (`dtoverlay=i2c-mux,pca9548`) also gives each sensor its own bus.

On another Linux computer, the I²C controllers come from the device tree; load the *i2c-dev* module (`sudo modprobe i2c-dev`) to get the */dev/i2c-N* devices.

If a kernel driver handles the sensor (`dtoverlay=i2c-sensor,bh1750` in *config.txt*), the address is busy and the driver says so: remove that overlay.

## Access rights

`/dev/i2c-*` belongs to the group **i2c** on Raspberry Pi OS. The user that runs the driver (the *vscp* user for the VSCP daemon) must be a member of it:

```bash
sudo usermod -aG i2c vscp
```

No root rights are needed.

## Use with the VSCP daemon

Add the driver to the daemon's configuration file (*/etc/vscp/vscpd.json*), see [Configure the driver](./configure.md), and put the driver's own configuration file in */etc/vscp/* (for example */etc/vscp/bh1750.json*). Restart the daemon:

```bash
sudo systemctl restart vscpd
```

## Build from source

See [Build the driver from source](./build.md).

[filename](./bottom-copyright.md ':include')
