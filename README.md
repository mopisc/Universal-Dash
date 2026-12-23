# Universal Dash

ESP-IDF firmware foundation for an ESP32-S3 digital dashboard.

## Board: Waveshare ESP32-S3-Touch-LCD-7

The project now has a board-specific support component for the Waveshare
ESP32-S3-Touch-LCD-7 (ESP32-S3, 16 MB flash, 8 MB octal PSRAM, 800 × 480 RGB
panel, onboard TJA1051T/3/1 CAN transceiver). The panel and capacitive touch
are **not initialized or rendered by this firmware yet**.

The board configuration uses CAN RX GPIO19, CAN TX GPIO20, and CH422G I2C on
SDA GPIO8/SCL GPIO9. Configure application runtime mux mode in `menuconfig`
under “Universal Dash board configuration”: CAN mode drives EXIO5 high; USB
mode drives EXIO5 low and does not start TWAI. Native USB D-/D+ and CAN share
GPIO19/20 through the board mux, so they cannot be active simultaneously in
the selected runtime mode. The board's UART Type-C port is separate and is the
documented programming/logging port. CAN mode routes the shared GPIO pair to
the transceiver; native USB device operation on that pair is unavailable in
CAN mode.

The CAN connector is the board's separate 2-pin HY2.0 connector. Its harness
pinout and connection to any ECU must be verified for the actual cable. This
project does not assume or connect a Holley 4-pin splitter pinout.

The board has a jumper-selectable onboard 120-ohm CAN termination resistor.
The menuconfig option “Document physical CAN termination jumper as enabled”
only records/logs the expected physical jumper state; it does not control the
resistor. Waveshare documents the CAN termination as connected by default,
with an NC option. Check the actual jumper and bus topology before connection;
the software setting's default does not describe the physical jumper state.

Board references: [Waveshare board documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-7),
[Waveshare ESP-IDF examples](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-7/tree/main/examples/ESP-IDF),
and the [Waveshare CH422G example definitions](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-5/blob/master/examples/ESP-IDF/05_IO_Test/lib/CH422G/CH422G.h)
for command addresses and EXIO output bits.

## Architecture

- `can_transport`: TWAI receive transport for extended Holley CAN frames.
- `holley_protocol`: protocol selection and platform-specific decoders.
- `signals`: normalized signal identifiers, values, units, and freshness.
- `display`: display-facing snapshot interface and initial placeholder renderer.
- `main`: application startup and component wiring.

The public Holley HEFI third-party protocol is implemented for Dominator and
Terminator X. Sniper V2 is represented as an unsupported protocol profile until
its distinct wire protocol and signal definitions are verified. Additional
platform profiles can be added without changing transport or display code.

CAN transport configuration is 1 Mbit/s, extended-frame receive only, and
listen-only (no ECU transmission). The decoder
validates the public protocol's command, broadcast target, HEFI source, 29-bit
identifier range, and ECU serial mask. Supported standard numeric fields use
the documented signed 24.8 representation. Closed-loop status remains
unavailable because the public table gives On/Off semantics without a raw
encoding. The decoder does not transmit on the ECU bus.

The voltage signal's dashboard label is **Volts**.

## Build

Use ESP-IDF v5.x with an ESP32-S3 target:

```sh
idf.py set-target esp32s3
idf.py build
```

Use `idf.py menuconfig` → “Universal Dash board configuration” to select CAN
or USB runtime mux mode and record the expected physical termination jumper
state. CAN mode is the default. The native USB path and CAN transceiver share
GPIO19/20, so choose USB mode for native USB runtime use. The display and touch
drivers remain unimplemented.

## Protocol source

Signal identifiers, payload layout, units, and scaling come from Holley's
public “HEFI 3rd Party CAN Communications Protocol” reproduced in the [NHRA
EFI Specifications, protocol section](https://www.nhraracer.com/Files/Tech/NHRA_EFI_Specifications_Rev10.pdf#page=102).
That document specifies 1 Mbit/s extended CAN, serial masking with `0xFFFFF800`,
8-byte monitor frames, signed fixed 24.8 values, and the monitor index table.
It does not document the Sniper V2 proprietary protocol, so this repository
does not decode Sniper V2 frames yet.
