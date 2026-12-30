# QSPI AMOLED controllers programming summary (CO5300, SH8601, RM67162, RM690B0)

Sources: Chipone *CO5300* Datasheet V0.01, 2023 (`CO5300.pdf`, 226 pages), Raydium *RM67162* Data Sheet Rev 0.0
(`RM67162.pdf`, 145 pages), Raydium *RM690B0* Data Sheet Rev V0.2 (`RM690B0.pdf`, 134 pages). **There is no public datasheet of the
SH8601**, its values are those of the drivers in section 7. The controllers are driven by the vic head `src/head/AMOLED.h`,
described in section 6.

## 1 Overview

| Controller | RAM | Panels | Panel offset |
|---|---|---|---|
| CO5300 | 480 x 480 x 24 bit, compressed 1:3 | 1.32", 1.43", 1.75" 466 x 466 round, 1.64" 280 x 456, 2.06" 410 x 502, 2.16" 480 x 480 | 6 (466), 20 (280), 22 (410) |
| SH8601 | - | 1.8" 368 x 448 | 0 |
| RM67162 | 400 x 400 x 24 bit | 1.91" 240 x 536 | 0 |
| RM690B0 | 480 x 600 | 2.41" 450 x 600 | 16 |

All use the MIPI Display Command Set with vendor registers on pages (FEh). Interfaces are MIPI DSI and SPI with one, two and four data lines.
Reset: RESX low 10 us (CO5300, RM67162) or 30 us (RM690B0), then up to 20 ms in sleep in and 120 ms in sleep out mode. All three
datasheets forbid a sleep out (11h) for 120 ms after the reset, and the init tables start with it: `io::init()` has to wait 120 ms after RESX.

## 2 Why they need their own head

| Property | CO5300 | RM67162 | RM690B0 | SH8601 |
|---|---|---|---|---|
| Window start and size even in X and Y | yes (2Ah, 2Bh) | yes | yes | yes (readme of the Espressif driver) |
| MADCTL mirrors | MY, MX | MY, MX | **MX only** | MX only (Espressif) |
| MADCTL exchanges rows and columns | **no** | yes | **no** | **no** |

A single pixel can't be written, and reading the neighbour pixels back is slow or not possible on QSPI. So the head needs a framebuffer, and
with it the orientation in software costs nothing.

## 3 QSPI protocol

Every transfer is one CSX low period: instruction (8 bit), address (24 bit), data. The address holds the command: `00h cmd 00h`.

| Instruction | Instruction and address | Data | Use |
|---|---|---|---|
| 02h | 1 line | 1 line | command with parameters |
| 03h | 1 line | 1 line | read |
| 32h | 1 line | 4 lines | pixels, address 002C00h (memory write) or 003C00h (continue) |
| 12h | 1 line, address on 4 lines | 4 lines | pixels |

RGB565 pixels are sent high byte first, bit 7 .. 4 of a byte on the lines 3 .. 0, then bit 3 .. 0.

The controllers can also hold CSX low over the complete frame. Packets with 3Ch are the documented way to continue after CSX
went high, so the io layer needs no state.

## 4 Commands used by the head

| Hex | Function |
|---|---|
| 11 / 10 | sleep out / in, 120 ms |
| 13 | normal display mode |
| 20 / 21 | inversion off / on |
| 28 / 29 | display off / on |
| 2A / 2B | column / row window, 16 bit start and end |
| 2C / 3C | memory write / continue |
| 35 | tearing effect line on (00h: vertical blanking only) |
| 36 | MADCTL, 00h: no mirror, RGB |
| 3A | 55h RGB565, 66h RGB666, 77h RGB888 |
| 51 | brightness 0 .. 255 |
| 53 | bit 5 brightness control on, bit 3 dimming; 28h after reset |
| 58 | sunlight readability enhancement, 00h off |
| 63 | brightness of the high brightness mode (CO5300, RM690B0) |
| C4 | bit 7: **SPI writes into the RAM**, 0 after reset. The Raydium datasheets: "Making sure to set SPI_WRAM=1 before host writes SRAM" |
| FE | command page, 00h = the commands of this table |

## 5 Init tables

- CO5300: the common part of the drivers; page 0, C4h 80h, brightness and enhancement registers.
- SH8601: standard commands only.
- RM67162: C4h, and the panel supplies on the pages 5 and 1 for the 1.91" panel of LilyGO. The Zephyr driver has a table with several hundred values
  for a round 1.2" 400 x 400 panel, which is not supported.
- RM690B0: page 20h with "MIPI off", SPI write and the SWIRE setting for the BV6804 power supply of the 2.41" panel.

## 6 The vic head `src/head/AMOLED.h`

```cpp
vic::head::AMOLED<Controller,                            // AMOLED_CO5300, AMOLED_SH8601, AMOLED_RM67162, AMOLED_RM690B0
                  Screen_Size_X, Screen_Size_Y,          // logical size
                  Orientation = drv::orientation_0,      // software
                  Offset_X = 0, Offset_Y = 0,            // panel offset in the RAM, even, independent of the orientation
                  Density  = 127>
AMOLED(io::handle_type device, std::uint16_t* buffer = nullptr);
```

- It is derived from the `RGB565` head (`RGB565.md`): the application gives the framebuffer of `Native_X * Native_Y` pixels, usually in the PSRAM
  (466 x 466: 434312 byte, 240 x 536: 257280 byte, 450 x 600: 540000 byte). Drawing, orientation, `pixel_get()`
  and the range of changed lines are those of the base.
- `present()` sends the changed panel lines in full width, extended to an even start and number. A full 466 x 466 frame takes 22 ms with 40 MHz
  QSPI, 40 lines 2 ms.
- io layer: every `io::write()` is one packet with a CSX low period. Option 0: all bytes on one line. Option 1: the first four
  bytes on one line, the rest on four. A packet has up to 256 pixels.
- Tearing: the TE output is on. The io layer can wait for it when it gets a packet with option 1 and 2Ch in the third byte, the
  first one of a `present()`.
- init: reset with 120 ms (`io::init()`), init table, 36h, 3Ah, the RAM is cleared, 29h, 51h D0h. Without a buffer the RAM is not cleared, so set the
  buffer before `init()`.
- Not covered: 4 wire SPI (some 1.91" modules), RGB888, reading, partial mode, deep standby.

## 7 Comparison with other drivers

| Driver | Controllers | Orientation | Even windows | TE | Framebuffer |
|---|---|---|---|---|---|
| vic | all four | 8, software | done by the head | on, for the io layer | required (application) |
| LovyanGFX | all four | registers, only what the controller can | windows with an odd column are dropped | on (CO5300, SH8601) | optional sprite |
| Arduino_GFX | all four | registers, only what the controller can | left to the application | on (RM690B0) | optional canvas |
| Espressif `esp_lcd` | CO5300, SH8601 | mirror only | left to the application (readme) | on | GUI library |
| LilyGO AMOLED | RM67162, RM690B0, SH8501 | RM67162: 4 | rounded in the LVGL helper | on (RM690B0) | GUI library |
| ESPHome `mipi_spi` | CO5300, RM690B0, the RM67162 boards of LilyGO | registers, else software | a setting | - | required |
| bb_spi_lcd | all four, ICNA3311 | registers | left to the application | on (CO5300) | optional |
| Zephyr | CO5300, RM67162 | - | reported as alignment | waits for the TE pin | GUI library |

- The even windows are the usual trap with these controllers: a wrong one is ignored or gives a distorted picture.
- Zephyr waits for the TE signal in the driver, in vic this belongs to the io layer which knows the pin.
- The RM690B0 also gets C4h 80h, which its datasheet demands; the other drivers rely on page 20h, 24h.
- Offsets: 466 x 466 panels 6 (ESPHome, Zephyr, Waveshare), 280 x 456: 20 (ESPHome), 410 x 502: 22 (LovyanGFX), 450 x 600: 16 (LovyanGFX,
  ESPHome).

Not tested with a real display yet.
