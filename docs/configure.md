# Configure the driver

The driver is configured with a JSON file, or a JSON string given to the driver in place of the path to the file. Sample files are in the *resources/* folder of the repository, and */usr/local/share/vscpl2drv-rpi-bh1750/bh1750.json* is installed with the driver.

## Adding the driver to the VSCP daemon

Add the driver to the level II driver section of the VSCP daemon configuration file (default */etc/vscp/vscpd.json*):

```json
"drivers" : {
  "level2" : [
    {
      "enable" : true,
      "name" : "light",
      "path-driver" : "/var/lib/vscp/drivers/level2/libvscpl2drv-rpi-bh1750.so",
      "path-config" : "/etc/vscp/bh1750.json",
      "guid" : "FF:FF:FF:FF:FF:FF:FF:FC:88:99:AA:BB:CC:DD:EE:03"
    }
  ]
}
```

| Option | Description |
|--------|-------------|
| `enable` | The driver is loaded if `true`. |
| `name` | A name of your choice for the driver instance. |
| `path-driver` | Path to the driver. |
| `path-config` | Path to the driver configuration file (described below). |
| `guid` | GUID of the driver instance. All measurement events carry it. |

## The configuration file

```json
{
    "debug" : false,
    "write" : false,
    "rx-filter" : "0,0,0,-,0,0,0,-",
    "max-queue-size" : 32000,
    "interval" : 10,
    "vscp-class" : 10,
    "coding" : "float",
    "index" : 0,
    "zone" : 0,
    "subzone" : 0,
    "auto-range" : true,
    "mode" : "high",
    "mtreg" : 69,
    "autodetect" : true,
    "autodetect-devices" : [],
    "report-errors" : true,
    "sensors" : [
    ],
    "logging" : {
      "console-enable-log": false,
      "console-log-level" : "info",
      "console-pattern" : "[vscpl2drv-rpi-bh1750 %c] [%^%l%$] %v",
      "file-enable-log": true,
      "file-log-level" : "info",
      "file-pattern" : "[vscpl2drv-rpi-bh1750 %c] [%^%l%$] %v",
      "file-path" : "/var/log/vscp/vscpl2drv-rpi-bh1750.log",
      "file-max-size" : 5242880,
      "file-max-files" : 7
    }
}
```

### Readings

| Option | Default | Description |
|--------|---------|-------------|
| `interval` | 10 | Seconds between the readings. Decimals are allowed; the least is 1 (a measurement in the dark takes 0.67 s). |
| `vscp-class` | 10 | Class of the measurement events, see [Events](./using.md#measurement-events). |
| `coding` | `"float"` | Data coding of CLASS1.MEASUREMENT: `"float"`, `"string"` or `"normalized"`. |
| `report-errors` | true | Send [CLASS1.ERROR](./using.md#error-events) when a sensor stops answering. |

The illuminance is always sent in lux, the standard unit (0) of illuminance.

### Mode and measurement time

| Option | Default | Description |
|--------|---------|-------------|
| `auto-range` | true | Pick the mode and measurement time by the light, see [Automatic range](./using.md#automatic-range). |
| `mode` | `"high"` | Measurement mode: `"high"` (1 lx per count at MTreg 69), `"high2"` (0.5 lx) or `"low"` (4 lx, but a measurement takes 24 ms instead of 180 ms). |
| `mtreg` | 69 | Measurement time register, 31-254. The count, and the time a measurement takes, grow in proportion to it: 254 counts 3.7 times as much as 69, and 31 counts 0.45 times as much. |

With `auto-range` on, `mode` and `mtreg` are the settings of the first reading; the driver then changes them as the light changes. With it off they are always used: a reading is at most 65535 counts, so for example mode high with MTreg 69 reaches 54 600 lx. A full count is logged as a warning.

lux = count / 1.2 × 69 / MTreg, and half of that in mode high2. The 1.2 is the datasheet's typical value; one sensor can differ from it by up to 20 %, so calibrate with `factor` if you need it exact.

### Finding the sensors

| Option | Default | Description |
|--------|---------|-------------|
| `autodetect` | true | Look for sensors when the driver starts. |
| `autodetect-devices` | `[]` | The I²C buses to look at. Empty: all `/dev/i2c-*`. |
| `index` | 0 | Sensor index of the first sensor found. The next ones get the next free indexes. |
| `zone`, `subzone` | 0 | Zone and subzone of the sensors found. |

Autodetection looks at addresses 0x23 and 0x5C on each bus. The BH1750 has no id register, so a device that takes the power-on command, makes a low resolution measurement and gives its count is taken for a BH1750. Another chip at one of those addresses (for example an AM2320 humidity sensor at 0x5C) could be taken for one: if the bus has such chips, list the buses in `autodetect-devices` or turn `autodetect` off and list the sensors in `sensors`. The sensors are found in bus number order, 0x23 before 0x5C, so the first gets `index`, the next the next index and so on. The log tells which bus and address got which index.

### Sensors

Sensors listed in `sensors` are always used, also when autodetection is off, and keep their settings:

```json
"sensors" : [
  { "device" : "/dev/i2c-1", "address" : "0x23", "name" : "living room", "index" : 0, "zone" : 1, "subzone" : 0 },
  { "device" : "/dev/i2c-1", "address" : "0x5C", "name" : "garden", "index" : 1, "zone" : 2, "subzone" : 0, "factor" : 1.1 }
]
```

| Option | Default | Description |
|--------|---------|-------------|
| `device` | (required) | The I²C bus, `/dev/i2c-N`. |
| `address` | 0x23 | The I²C address, as a number (35) or a string (`"0x23"`): 0x23 with the ADDR pin low, 0x5C with it high. |
| `name` | the bus | Name in the log. |
| `index` | `index` | Sensor index of the events. |
| `zone`, `subzone` | `zone`, `subzone` | Zone and subzone of the events. |
| `factor` | 1 | The reading is multiplied by this, to calibrate the sensor (for example behind a window or a diffuser). |
| `offset` | 0 | Lux added to the reading after the factor. |
| `enable` | true | Set to false to leave the sensor out. |

A listed sensor that does not answer is still used: the driver reports it with CLASS1.ERROR and starts sending its readings when it answers. Autodetection skips the bus and address pairs listed in `sensors`. The driver does not start if no sensor is listed and none is found.

### Simulated sensors

For tests without hardware, a device can be `simulate:<lux>` (a sensor at address 0x23 that always sees that much light; it takes the sensor's commands, so modes, MTreg and the automatic range work as with a real sensor) or `simulate:none` (a missing sensor).

### General

| Option | Default | Description |
|--------|---------|-------------|
| `debug` | false | Log every reading and every change of mode and measurement time. |
| `write` | false | Not used: the driver has no settings that can be changed remotely. |
| `rx-filter` | all | Filter for the events from the host. The driver does not act on them. |
| `max-queue-size` | 32000 | Maximum number of events in the queues. |

### Logging

| Option | Description |
|--------|-------------|
| `console-enable-log` | Log to the console. |
| `console-log-level` | off, critical, error, warn, info, debug or trace. |
| `console-pattern` | [spdlog pattern](https://github.com/gabime/spdlog/wiki/3.-Custom-formatting). |
| `file-enable-log` | Log to a file. |
| `file-log-level` | off, critical, error, warn, info, debug or trace. |
| `file-pattern` | spdlog pattern. |
| `file-path` | The log file. The user that runs the driver must be allowed to write it. |
| `file-max-size` | Size in bytes at which the file is rotated. |
| `file-max-files` | Number of rotated files kept. |

[filename](./bottom-copyright.md ':include')
