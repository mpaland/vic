# EPD_1IN69E programming summary

Sources: the data sheet of the panel, Waveshare *1.69inch e-Paper (E)* (interface, supply, optical data), and the
example `EPD_1in69e.cpp` of github.com/waveshareteam/ESP32-S3-ePaper-1.69-ER2. The 1.69" panel has 400 x 400 pixels in
six colors (black, white, yellow, red, blue, green) and is driven by the vic head `src/head/EPD_1IN69E.h`. The data
sheet has no register description and does not name the controller: the commands and their values below are those of
the example. The names follow the command set the Jadard and UltraChip e-paper controllers share (`JD79667.md`).

## 1 Overview

| Item | Value |
|---|---|
| Panel | 400 x 400 pixels, six colors, no backlight; the picture stays without supply |
| Controllers | two, each 200 columns x 400 rows: the primary one (CSB1) drives the odd columns, the secondary one (CSB2) the even ones |
| Interface | 4-wire SPI, mode 0, MSB first: SCK, DIN, DC and two chip selects; DIN is the ONE data line for both directions |
| Clock | 5 MHz for writes, 1 MHz for reads |
| Chip select | off after EACH byte, also within the frame data: in a longer block the controllers lose the write position, parts of the picture are missing or land in a wrong place |
| Other pins | RST_N (low = reset), BUSY_N (low = busy, both controllers), MS (cascade select, switched by the init) |
| Refresh | full only, about 18 s |
| Temperature | 0 .. 50 degC |

## 2 Frame data

One plane of 400 rows x 100 bytes per controller, 4 bit per pixel, bits 7:4 = left pixel. The byte `x / 4` of a row holds
the columns 4n + 1 and 4n + 3 in the plane of the primary controller, 4n and 4n + 2 in that of the secondary one.

| Code | Color |
|---|---|
| 0 | black |
| 1 | white |
| 2 | yellow |
| 3 | red |
| 5 | blue |
| 6 | green |

## 3 Commands

DC = 0 for the command, 1 for the parameters. "both" = both chip selects at once.

| Hex | Name | Use |
|---|---|---|
| 00 | panel setting | 0F 69 while the panel is read, 13 E9 for the refresh; the secondary controller gets 17 E9 in front of its data |
| 01 | power setting | primary: 0F and the five values of the panel (94); secondary: 00 00, the primary controller supplies both |
| 02 | power off | 00, then BUSY |
| 04 | power on | then BUSY |
| 06 | booster soft start | D7 DE 12 |
| 07 | deep sleep | A5; only a hardware reset ends it |
| 10 | frame data | the plane of the selected controller |
| 12 | refresh | 00, then BUSY for the whole refresh |
| 40 | temperature | two bytes are read: degrees, fraction |
| 61 | resolution | 00 C8 01 90: 200 x 400 |
| 82 | VCOM | the value of the panel (F0) |
| 94 | supply voltages | read: a dummy byte and five values; only after F5 A5 |
| E0 | cascade | 03 while the panel is read, 01 for the refresh |
| E3 | power saving | 01 |
| E5 | forced temperature | the temperature read from the primary controller, for both |
| F0 | read the OTP memory | a dummy byte, then the memory; VCOM is byte 207 |
| F5 | unlock | A5 opens 94, 00 closes it |
| 13, 66, E9 | - | 00 00; 49 55 13 5D 05 10; 01: not named by the example |

## 4 Sequences

Init:

1. Hardware reset with MS low (RST_N high 30 ms, low 30 ms, high 10 ms), wait for BUSY, then a second one with MS high, MS low,
   wait for BUSY.
2. Temperature: 00 both, 40 primary, 100 ms, BUSY, read two bytes from the primary controller.
3. MS high: 00, 01, E0 03, E5 with the temperature, BUSY, power on, power off. MS low.
4. Read VCOM (F0) and the supply voltages (F5 A5, 94, F5 00) from the primary controller.
5. Hardware reset with MS high, MS low, then the settings of the refresh: 66, 13, E0 01, 00, 01, 06, 61, 82, E3, E9.

Refresh: for each controller 00 and 10 with its plane, then for both power on, 12, BUSY, power off.

Shutdown: RST_N low 1 ms, high 10 ms, 07 A5 to the secondary controller, 50 ms, 07 A5 to the primary one, 100 ms.

## 5 The vic head

```cpp
vic::head::EPD_1IN69E<Orientation = orientation_0>
EPD_1IN69E(io::handle_type device);
```

| Function | Does |
|---|---|
| `init()`, `shutdown()` | the sequences above; `init()` also ends the deep sleep |
| `ready()` | false: the panel did not answer `init()`, or a controller stayed busy; `present()` then does nothing |
| `set_dither(true)` | a color is mixed from the six with an ordered 8 x 8 pattern (pictures), instead of the nearest one |
| `otp_vcom()`, `otp_power()` | the values read from the panel |
| `framebuffer(plane)` | the plane of a controller |

- The two planes (80000 bytes) are part of the object. They are kept in the format of the controllers, so `present()`
  sends them as they are.
- `present()` runs a refresh only when something changed. Draw a whole picture under `dc::present_lock()`.
- Every wait for BUSY has a limit (5 s in the init, 45 s for a refresh). The panel is not refreshed with values that could
  not be read: an answer with all bits equal (a line that stands still) counts as not read.
- Black and white are swapped, a screen which is made for a dark display is black on white paper. In the picture mode
  (`picture_mode()`) they are not, the other colors and `color::none` (white paper) are the same in both.
- Cyan and magenta are nearest to blue.

io layer:

| Call | Option | Meaning |
|---|---|---|
| `io::init()` | - | supply on, RST_N high, MS low, chip selects off |
| `io::write()` | bits 1:0 = 0 / 1, bit 4, bit 5 | command / data (DC), chip select of the primary / secondary controller; both may be set |
| `io::write()` | 2 | one byte of levels: bit 0 = RST_N, bit 1 = MS |
| `io::read()` | bits 1:0 = 1, bit 4 | one data byte of the primary controller over DIN |
| `io::read()` | 2 | bit 0 = 1 while BUSY_N is low |

A plane arrives in one `io::write()` of 40000 bytes; an io layer with a smaller transfer limit splits it and keeps the chip
select low. Reads need a slower clock than writes.
