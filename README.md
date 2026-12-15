# ADS-B Portable Receiver

A handheld receiver that shows nearby flights. It was the final project for ECE 445L
(Embedded Systems Design Lab) at UT Austin in spring 2024. It runs on a TI TM4C123
(Cortex-M4) microcontroller, uses a custom KiCad PCB, and has a 1.8" ST7735 TFT screen.

The device collects ADS-B style flight data (ICAO address, callsign, destination,
position, altitude and speeds), keeps the 10 most recent flights, and shows them one
per page. Buttons switch between pages and refresh the data.

## How it works

- **433 MHz link (working):** two boards with HC-12 transceiver modules. One board runs
  as a transmitter and sends encoded test flight data
  (`sw/src/ADSBTestData.h`, `sw/src/encoder.c`). The other board receives it, decodes it
  (`sw/src/adsbDecoder.c`) and displays it (`sw/src/Display.c`).
- **978 MHz UAT receive (unfinished):** the PCB has a Silicon Labs Si4362 receiver for
  real UAT ADS-B broadcasts. The SPI driver is in `sw/src/si4362.c`. It was rewritten
  after the course to fix the SPI handling, but it has only been tested against a
  simulated radio, not on the board. `sw/src/uat.c` decodes UAT ADS-B frames
  (RTCA DO-282B): it applies Reed-Solomon error correction and reads the address,
  position, altitude, velocities and callsign. The 978 MHz button switches the
  receiver to this path. The radio settings in `sw/src/radio_config_Si4362.h` were
  generated for 434 MHz and must be generated again in Silicon Labs WDS for 978 MHz
  before real frames can arrive (see the notes in `sw/src/si4362.h`).

Set `ADSB_MODE` in `sw/src/main.c` to `ADSB_TRANSMITTER` or `ADSB_RECIEVER` to choose
which role a board runs.

## Hardware

| Part | Connection |
| --- | --- |
| ST7735 TFT | SSI0: PA2 SCLK, PA3 CS, PA5 MOSI, PA6 D/C, PA7 RESET, PB0 SD CS |
| HC-12 (433 MHz) | UART2: PD6 RX, PD7 TX, PB2 SET |
| Si4362 (978 MHz) | SSI1: PD0 CLK, PB3 nSEL, PD2 SDO, PD3 SDI; PE0–PE3 GPIO, PE4 SDN, PE5 nIRQ |
| Buttons | PC4–PC7, each with a 10k pull-up |
| Debug LEDs | PF1–PF3 |

The pin list is also in `Used Pins.txt`, and the full list is in the header comment of
`sw/src/main.c`.

- `hw/adsb_receiver/` has the final KiCad schematic and PCB, plus Gerber and
  pick-and-place outputs in `production/`.
- `hw/baseline_project/` is the course's baseline board, which the design started from.
- `deliverables/` has the bill of materials and the datasheet list.

## Software layout

```
sw/src/   application code: main, HC-12 and Si4362 drivers, ADS-B encoder/decoder, display, buttons
sw/inc/   TM4C driver library provided by the course (J. Valvano)
sw/lib/   small helper libraries (filters, RGB LED)
```

## Next step: CC1312R radio

The Si4362 tops out at 1 Mbps with an 850 kHz receive filter, while UAT runs at
1.04 Mbps and needs about 1.6 MHz of bandwidth. The most promising fix is a TI
CC1312R as a radio coprocessor: it covers 978 MHz, its receive filter is wide enough
for UAT, and it has its own Arm core to run the radio. The TM4C would keep the display,
buttons, HC-12 link and flight list. The CC1312R would also run the Reed-Solomon error
correction and send the TM4C only corrected frames, over the same SPI pins the Si4362
uses now. The plan, wiring and open questions are in
[docs/cc1312r-next-step.md](docs/cc1312r-next-step.md).

## Building

Open `sw/src/adsb.uvprojx` in Keil uVision 5, with the TM4C123GH6PM device pack
installed. Then build and flash it to the board or to an EK-TM4C123GXL LaunchPad.

## Team

Christopher Rodolph, Jimmy Mahon, Pierce Mannikarote and Chieh-An Chen. The course
drivers in `sw/inc` are by Jonathan Valvano and the ECE 445L staff.
