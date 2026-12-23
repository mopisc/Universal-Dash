# Universal Dash Code Review

Updated during the Waveshare ESP32-S3-Touch-LCD-7 hardware safety pass. The original uaDASH repository was not changed. No commit or push was made.

## Files in this project

The project files are those listed below; this pass modified `README.md`,
`components/board_waveshare_touch_lcd_7/board_support.c`, and this report.

| File | Role |
| --- | --- |
| `README.md` | Architecture, board wiring/mux/termination notes, build instructions, protocol support, and references. |
| `CMakeLists.txt` | ESP-IDF project entry point. |
| `sdkconfig.defaults` | ESP32-S3 target, 16 MB flash, and octal PSRAM defaults. |
| `main/CMakeLists.txt` | Registers application and component dependencies. |
| `main/Kconfig.projbuild` | Runtime USB/CAN mux choice, I2C clock, and informational jumper expectation. |
| `main/app_main.c` | Initializes board support, selects Dominator, starts CAN only in CAN mode. |
| `components/board_waveshare_touch_lcd_7/CMakeLists.txt` | Board component registration. |
| `components/board_waveshare_touch_lcd_7/include/board_config.h` | Board GPIOs, display dimensions, and CH422G EXIO5 ID. |
| `components/board_waveshare_touch_lcd_7/include/board_support.h` | Board initialization and USB/CAN mode API. |
| `components/board_waveshare_touch_lcd_7/board_support.c` | I2C/CH422G initialization, safe output mask, mux selection, termination expectation log. |
| `components/can_transport/CMakeLists.txt` | CAN component registration. |
| `components/can_transport/include/can_transport.h` | Normalized received frame and transport API. |
| `components/can_transport/can_transport.c` | Listen-only TWAI receive path. |
| `components/holley_protocol/CMakeLists.txt` | Protocol component registration. |
| `components/holley_protocol/include/holley_protocol.h` | Profiles, decoder, and RTC accessor APIs. |
| `components/holley_protocol/holley_protocol.c` | Validates documented HEFI ID fields and decodes documented monitor values. |
| `components/signals/CMakeLists.txt` | Signal component registration. |
| `components/signals/include/signals.h` | Normalized signal identifiers and value API. |
| `components/signals/signals.c` | Signal storage, names, units, including `Volts`. |
| `components/display/CMakeLists.txt` | Display component registration. |
| `components/display/include/display.h` | Display interface declarations. |
| `components/display/display.c` | No-op display placeholder; no physical display/touch implementation. |
| `tests/host/Makefile` | Host decoder test build/run command. |
| `tests/host/test_decoder.c` | Deterministic tests based on published protocol examples and invalid ID mutations. |
| `tests/host/stubs/esp_err.h` | Minimal host definitions for ESP errors. |
| `CODE_REVIEW.md` | Review and integration record. |

## Holley protocol status

- **Dominator:** shared public HEFI third-party monitor decoder implemented.
- **Terminator X:** uses the same decoder; no separate protocol implementation.
- **Sniper V2:** disabled; initialization returns `ESP_ERR_NOT_SUPPORTED`.
- **Additional platforms:** unsupported placeholders until their protocol is verified.

Protocol assumptions are sourced from the public “HEFI 3rd Party CAN Communications Protocol” (2015), reproduced in the [NHRA EFI Specifications, protocol section](https://www.nhraracer.com/Files/Tech/NHRA_EFI_Specifications_Rev10.pdf#page=102), pp. 95–98. The decoder records this citation.

The decoder validates 29-bit range, command bit 28, target bits 27:25 = broadcast 7, source bits 13:11 = HEFI 2, and monitor channel bits 24:14 after serial mask `0xFFFFF800`. Index 0 bytes 0–3 are big-endian RTC `uint32_t`, bytes 4–7 RPM. Closed-loop On/Off remains unavailable because its raw representation is undocumented. Standard signals map through index 19; main Rev Limit On/Off and user-defined indices 20–24 remain unmapped. Host fixtures use the published examples `0x1E001000` RPM, `0x1E021000` barometric pressure/coolant, and `0x1E025000` oil pressure/voltage. Negative tests mutate ID fields and do not claim the mutated values are valid protocol frames.

## Waveshare hardware verification

- Board GPIO assignments are CAN RX GPIO19, CAN TX GPIO20, I2C SDA GPIO8, SCL GPIO9, sourced from the [official Waveshare board interface table](https://docs.waveshare.com/ESP32-S3-Touch-LCD-7). Board config also records 800×480, 16 MB flash, and 8 MB PSRAM. Display and touch are not implemented.
- CH422G commands follow the [official Waveshare LCD-7 ESP-IDF implementation](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-7/blob/main/examples/ESP-IDF/components/esp32_rgb_lcd/esp32_rgb_lcd_port.c): I2C command address `0x24`, output-enable value `0x01`, then output byte at command address `0x38`. The code uses that enable-then-mask order.
- CAN mode writes mask `0x30`: EXIO4 high, EXIO5 high. USB mode writes `0x10`: EXIO4 high, EXIO5 low. Thus EXIO5 is the only mode-dependent bit. EXIO0, 1, 2, 3, 6, and 7 stay low in both modes.
- EXIO effects in official readable material: EXIO0 no documented function; EXIO1 touch reset; EXIO2 display/backlight enable; EXIO3 LCD reset (visible in Waveshare example masks); EXIO4 active-low SD card select; EXIO5 USB/CAN select (low USB, high CAN). EXIO6 and EXIO7 are not assigned in the readable official interface table/example; both remain low and their effects are not claimed verified. The [official schematic PDF](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-7/ESP32-S3-Touch-LCD-7-Sch.pdf) is available, but online text extraction did not expose all EXIO net labels. Verify EXIO6/7 from the board revision schematic/netlist before relying on those pins.
- I2C uses legacy ESP-IDF `driver/i2c.h`, GPIO8/9, configurable 100 kHz default, and internal pull-up enable matching Waveshare example setup. `i2c_driver_install` accepts `ESP_ERR_INVALID_STATE` as already installed; on subsequent CH422G write error, the driver is deleted only if this function installed it. This code has not been compiled against an exact ESP-IDF release.
- TWAI source inspection confirms `TWAI_MODE_LISTEN_ONLY`, `TWAI_TIMING_CONFIG_1MBITS()`, accept-all filter followed by software rejection of standard frames and IDs outside 29 bits, GPIO20 TX/GPIO19 RX. There are no `twai_transmit` calls. No Holley bus connection or CAN transmission was performed.
- GPIO19/20 are shared by native USB D-/D+ and CAN RX/TX; those modes cannot be active simultaneously. The board’s UART Type-C programming/log port is separate per the [official user guide](https://docs.waveshare.com/ESP32-S3-Touch-LCD-7/Instructions-For-Use). USB mode skips TWAI startup.
- CAN connector is a separate 2-pin HY2.0. Harness mapping to CAN high/low is unverified; no Holley 4-pin splitter pinout is assumed.
- The official user guide says the physical 120-ohm CAN termination resistor is connected by default and provides an NC selection. Confirm the actual jumper and bus topology before connecting. Menuconfig only records/logs expected physical state and does not operate the resistor. Its default is enabled to reflect the documented factory jumper state; disable it when the physical jumper is NC or disconnected.
- Waveshare sources: [board docs](https://docs.waveshare.com/ESP32-S3-Touch-LCD-7), [user guide](https://docs.waveshare.com/ESP32-S3-Touch-LCD-7/Instructions-For-Use), [ESP-IDF examples](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-7/tree/main/examples/ESP-IDF), [CH422G implementation](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-7/blob/main/examples/ESP-IDF/components/esp32_rgb_lcd/esp32_rgb_lcd_port.c), and [schematic PDF](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-7/ESP32-S3-Touch-LCD-7-Sch.pdf).

## Build and test results

Host test attempt, `make -C tests/host test`, failed before compilation. Exact PowerShell output:

```text
make:
Line |
   2 |  make -C tests/host test
     |  ~~~~
     | The term 'make' is not recognized as a name of a cmdlet, function, script file, or executable program.
Check the spelling of the name, or if a path was included, verify that the path is correct and try again.
```

ESP-IDF build attempt, `idf.py build`, failed before configuration. Exact PowerShell output:

```text
idf.py:
Line |
   2 |  idf.py build
     |  ~~~~~~
     | The term 'idf.py' is not recognized as a name of a cmdlet, function, script file, or executable program.
Check the spelling of the name, or if a path was included, verify that the path is correct and try again.
```

Environment inspection found no `cc`, `gcc`, `clang`, `clang-cl`, `cl`, `make`, `nmake`, `idf.py`, or `cmake`. `IDF_PATH` and `IDF_TOOLS_PATH` were unset; `python` and `python3` resolve only to Windows Store launchers. Host tests did not run and no successful ESP-IDF build is claimed. The repository says ESP-IDF v5.x but does not pin an exact release, so the intended release is unspecified. No compiler errors have been assessed.

## Remaining work before hardware use

1. Select/install an exact ESP-IDF v5.x release and host C compiler plus make (or equivalent); then build and run host decoder tests.
2. Verify EXIO6/7 against a legible schematic/netlist for this board revision.
3. Verify the 2-pin HY2.0 harness mapping to CAN high/low; do not assume a Holley splitter mapping.
4. Confirm physical termination jumper position against complete bus topology.
5. Test CH422G startup and EXIO5 mux behavior on the board, with no ECU connected.
6. Implement panel and capacitive touch drivers separately; display remains an honest placeholder.
7. Validate Dominator/Terminator X against the actual ECU configuration. Keep Sniper V2 disabled until verified protocol data exists.

No commit or push was made.
