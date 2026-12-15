# Next step: TI CC1312R as the 978 MHz radio

Status: proposal, not started. Nothing here has been built or tested.

## Why replace the Si4362

The Si4362 was picked because it was one of the few low-cost receivers that tunes
up to about 1 GHz, which covers UAT at 978 MHz. Two of its limits make UAT hard,
though:

| | UAT needs | Si4362 offers |
| --- | --- | --- |
| Data rate | 1.041667 Mbps | 1 Mbps maximum |
| Receive filter | about 1.6 MHz (±312.5 kHz deviation at 1.04 Mbps, Carson's rule) | 850 kHz maximum |
| Preamble | none: frames start with a 36-bit sync word | packet handler normally trains on a 1010... preamble |

The filter is the bigger problem: it passes only about half of the UAT signal, which
costs sensitivity and causes bits to smear into each other. The 4% data-rate gap is
not a 4% packet loss. Clock recovery either tracks the faster bits or loses the whole
frame (an untracked 4% error slips about 17 bits over a 48-byte frame). The
Reed-Solomon code in `sw/src/uat.c` can repair 6-7 bad bytes per frame, but not a lost
lock.

## Why the CC1312R

- **Band:** one of its listed frequency bands is 861-1054 MHz, which includes 978 MHz.
- **Bandwidth:** TI's datasheet includes a 2-GFSK example at 1 Mbps with ±350 kHz
  deviation and a 2.2 MHz receive filter. That is very close to UAT (±312.5 kHz at
  1.04 Mbps) and wide enough for the full signal.
- **It is a microcontroller:** the CC1312R pairs the radio with its own Arm Cortex-M4F
  application core, so it can run the radio by itself and hand finished frames to the
  TM4C.
- **Same vendor and tools as the TM4C:** TI SimpleLink Low Power SDK, SmartRF Studio
  for radio settings, and Code Composer Studio.

The open risk is the same 4% data-rate question: the main 2-GFSK mode is specified
from 20 to 1000 kbps. Whether it can be set to 1041.667 kbps, or tolerates it when set
to 1000 kbps, has to be checked in SmartRF Studio and on the bench (see "Open
questions").

## Proposed split: CC1312R runs the radio, TM4C runs everything else

```
            978 MHz antenna
                  |
           +-------------+        SPI (SSI1) + 2 GPIOs        +---------------------+
           |  CC1312R    | <--------------------------------> |  TM4C123            |
           |  radio +    |   corrected UAT frames + RSSI      |  display, buttons,  |
           |  error      |                                    |  HC-12, flight list,|
           |  correction |                                    |  field decoding     |
           +-------------+                                    |                     |
                                                              +---------------------+
```

**CC1312R firmware (new, small):**

1. Configure the proprietary 2-GFSK mode at 978 MHz, about 1.04 Mbps, with a receive
   filter of about 2 MHz.
2. Sync word: the low 32 bits of the 36-bit ADS-B sync, `0xACDDA4E2`, MSB first.
3. Fixed packet length of 48 bytes (one Long frame; Basic frames use the first 30),
   with the radio's CRC turned off, since UAT uses Reed-Solomon instead.
4. On each received packet, run Reed-Solomon error correction with
   `uat_CorrectFrame()` from `sw/src/uat.c`. The file is plain C with no TM4C
   dependencies, so it ports as is. Drop frames it cannot correct.
5. Queue each corrected frame (its data bytes, frame type, bytes corrected and RSSI)
   and raise the data-ready line. Only valid frames cross the link, and the TM4C no
   longer spends time on error correction.

**TM4C side (mostly reuse):**

- Keep the field decoding (`uat_Decode()`), `Flight_Merge`, the display and the
  buttons unchanged. The error-correction half of `uat.c` moves to the CC1312R.
- Replace `sw/src/si4362.c` with a small link driver (`cc1312.c`) that reads corrected
  frames over SPI when the data-ready line goes low.
- Change `adsb_si4362_parser()` (renamed to something like `adsb_uat_parser()`) to call
  `uat_Decode()` directly instead of `uat_CorrectFrame()` first.

**Wiring: reuse the Si4362 pins**, so the TM4C side of the PCB barely changes:

| TM4C pin | Si4362 use today | CC1312R use |
| --- | --- | --- |
| PD0 SSI1Clk | SPI clock | SPI clock (CC1312R as SPI peripheral) |
| PD3 SSI1Tx | SDI | SPI data in to CC1312R |
| PD2 SSI1Rx | SDO | SPI data out from CC1312R |
| PB3 | nSEL | chip select |
| PE5 | nIRQ | data ready (CC1312R output, active low) |
| PE4 | SDN | CC1312R reset (TM4C output) |
| PE0-PE3 | radio GPIO | spare; one could carry a "radio alive" heartbeat |

A UART link would also work: the TM4C has spare UARTs, and it needs fewer wires. SPI
is suggested because the pins and the TM4C driver structure already exist.

**Link protocol (suggested):** each message from the CC1312R is
`0xA5, frame type (1 = Basic, 2 = Long), length (18 or 34), data bytes, bytes corrected,
RSSI (signed dBm), checksum`. Only the data bytes are sent, since the parity bytes are
no longer needed once the frame is corrected. The bytes-corrected count and RSSI give
the TM4C a measure of link quality to show or log. The TM4C reads each message in one
SPI transaction while holding chip select low. A command channel the other way (TM4C
to CC1312R) can carry "start RX", "stop RX" and "report status".

## Suggested plan

1. **Bench test with two LaunchPads:** an LP-CC1312R7 and the EK-TM4C123GXL, wired
   with jumpers. Note that the LP-CC1312R7 antenna and matching network are tuned for
   868/915 MHz, so 978 MHz reception will be weaker than on a board tuned for it. Use a
   978 MHz antenna on the LaunchPad's RF connector if it has one.
2. **Prove reception first:** in SmartRF Studio, set up the receive settings above and
   check whether packets arrive near an airport or from a UAT test source. If a
   software radio (RTL-SDR plus dump978) is available, run it next to the LaunchPad and
   compare frames.
3. **Write the CC1312R firmware** to correct frames and forward them over SPI. The host
   test that checks `uat.c` against dump978 can be reused to check the port.
4. **Swap the TM4C driver** from `si4362.c` to `cc1312.c`. The rest of the receive path
   stays.
5. **New PCB revision:** replace the Si4362 with a CC1312R (or a TI CC1312 module), with
   the matching network tuned for 978 MHz, using the pin mapping above.

## Open questions

- Can the CC1312R radio be set to exactly 1041.667 kbps? If not, does it still decode
  at 1000 kbps with enough frames passing Reed-Solomon?
- Can it detect a packet from the sync word alone, with no preamble?
- Sensitivity at 978 MHz with a matching network retuned from the 868/915 MHz reference
  design.
- Power: the extra chip draws current. The datasheet lists about 5.4 mA receive at
  868 MHz for the CC1312R7, which is low next to the display.

## Other options considered

- **RTL-SDR + Raspberry Pi running dump978:** known to work for UAT (Stratux and
  FlightAware use it), but it replaces the TM4C handheld design rather than extending
  it.
- **Microchip AT86RF215IQ:** covers 779-1020 MHz and outputs raw I/Q samples at up to
  4 MS/s, but needs an FPGA to demodulate.
- **FPGA UAT receiver IP:** works, but needs both an FPGA and a separate RF front end.

## Sources

- [CC1312R datasheet (TI)](https://www.ti.com/lit/gpn/cc1312r)
- [CC1312R datasheet, 1 Mbps / 2.2 MHz example (TI, Japanese edition)](https://ti.com/document-viewer/ja-jp/CC1312R/datasheet/GUID-E3CA4A4B-D694-451F-86D2-D8BA0721237B)
- [CC1312R7 datasheet (TI)](https://www.ti.com/lit/gpn/cc1312r7)
- [LP-CC1312R7 LaunchPad (TI)](https://ti.com/tool/LP-CC1312R7)
- [Si4362 datasheet (Silicon Labs)](https://www.silabs.com/documents/public/data-sheets/Si4362.pdf)
- [dump978 UAT decoder](https://github.com/mutability/dump978)
