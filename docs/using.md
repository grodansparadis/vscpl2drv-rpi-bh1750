# Events and wiring

## Wiring on a Raspberry Pi

The BH1750 is connected to the Raspberry Pi's I²C bus 1:

| BH1750 board (GY-302) | Raspberry Pi pin | Signal |
|-----------------------|------------------|--------|
| VCC | 1 (3.3 V) | Power. Most boards also take 5 V, but 3.3 V keeps the bus at the Pi's level. |
| GND | 6 | Ground |
| SDA | 3 (GPIO 2) | I²C1 SDA (`/dev/i2c-1`) |
| SCL | 5 (GPIO 3) | I²C1 SCL |
| ADDR | GND, or 1 (3.3 V) | Address 0x23 (low or not connected on most boards) or 0x5C (high) |

The Pi has pull-up resistors on pins 3 and 5. Two sensors can share the bus with ADDR low on one and high on the other. Keep the I²C wires short, under a metre or so; for longer runs use a bus extender.

Mount the sensor where it sees the light you want to measure, and not the light of a lamp or display next to it. A window, a cover or a diffuser in front of it takes away light: correct for that with `factor`.

## Measurement events

Every `interval` seconds the driver sends one event per sensor, with the type illuminance (25) and the unit lux (0). The class and its data depend on `vscp-class`:

| `vscp-class` | Class | Data |
|--------------|-------|------|
| 10 (default) | [CLASS1.MEASUREMENT](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.measurement) | Byte 0: coding, unit and sensor index (0-7). Bytes 1-: the value as a float, a string or a normalized integer (`coding`). |
| 60 | [CLASS1.MEASUREMENT64](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.measurement64) | The value as a double. |
| 65 | [CLASS1.MEASUREZONE](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.measurezone) | Byte 0: index, byte 1: zone, byte 2: subzone, bytes 3-: the value as a normalized integer. |
| 70 | [CLASS1.MEASUREMENT32](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.measurement32) | The value as a float. |
| 1040 | [CLASS2.MEASUREMENT_STR](https://grodansparadis.github.io/vscp-doc-spec/#/./class2.measurement_str) | Byte 0: index, byte 1: zone, byte 2: subzone, byte 3: unit, bytes 4-: the value as a string. |
| 1060 | [CLASS2.MEASUREMENT_FLOAT](https://grodansparadis.github.io/vscp-doc-spec/#/./class2.measurement_float) | Byte 0: index, byte 1: zone, byte 2: subzone, byte 3: unit, bytes 4-11: the value as a double. |

All multi-byte values are sent MSB first. CLASS1.MEASUREMENT has room for sensor index 0-7 only (the three lowest bits are used); use class 65, 1040 or 1060 for more sensors, or for zone and subzone.

### Examples

250 lx from sensor 0 as CLASS1.MEASUREMENT with float coding (the default):

```
class 10, type 25, data A0,43,7A,00,00
```

0xA0 is float coding (101), unit lux (00) and sensor index 0 (000). 0x437A0000 is 250.0.

The same as CLASS2.MEASUREMENT_FLOAT with index 3, zone 1 and subzone 2:

```
class 1060, type 25, data 03,01,02,00,40,6F,40,00,00,00,00,00
```

## Automatic range

How much light one count is depends on the mode and the measurement time register (MTreg). With `auto-range` on (the default), the driver uses the most sensitive of these settings that keeps the light under 50 000 counts:

| Mode | MTreg | lx per count | Most light | Measurement time |
|------|-------|--------------|------------|------------------|
| high2 | 254 | 0.11 | 7 400 lx | up to 0.67 s |
| high | 69 | 0.83 | 54 600 lx | up to 0.19 s |
| high | 31 | 1.85 | 121 000 lx | up to 0.09 s |

After a measurement, the driver works out which setting fits the light and, if it is another one, makes a new measurement with it right away. A full count (65535) only tells that there is more light, so then the next less sensitive setting is tried. A reading is sent when the setting fits, or after four changes, so when the light changes a lot a reading comes up to a second or two late; it is not sent with the wrong setting.

The first reading is made with `mode` and `mtreg` (high and 69). Each sensor has its own settings. Every reading is a one-time measurement: the sensor powers itself down when it is done and uses almost no current between the readings.

## Error events

When a sensor stops answering (it does not acknowledge on the I²C bus), the driver sends [CLASS1.ERROR](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.error), type 13 (hardware error), once:

| Byte | Content |
|------|---------|
| 0 | Sensor index |
| 1 | Zone |
| 2 | Subzone |

No reading is sent for the sensor while the error lasts. When it answers again, the readings start again; the measurement time register, which the sensor forgets when it loses power, is sent again with the first measurement. Turn the error events off with `"report-errors" : false`; the log still has the errors.

## Events to the driver

The driver acts on no events from the host.

[filename](./bottom-copyright.md ':include')
