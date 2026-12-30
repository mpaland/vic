---
title: burnin_guard
description: Burn-in protection for OLEDs in front of any other head. Shifts the picture, dims the display in stages and counts the wear.
sidebar:
  order: 53
---

The pixels of an OLED get darker with the time they are lit. A picture that never changes, like a status bar or a
frame, wears out its own pixels only and stays visible as a dark shadow: it burns in. The `burnin_guard` head sits in
front of the display and

- **shifts** the picture slowly, one pixel at a time, so the edges don't stay at the same place,
- **dims** the display in stages and switches it off when nobody uses it,
- counts the wear of every area in an optional **wear map**.

It works with every head and without a copy of the picture: the drawing goes through to the display.

![Burn-in protection demo](/vic/media/demo_burnin.gif)

```cpp
#include "head/burnin_guard.h"
```

:::note
Shifting makes the edges of a burnt-in picture soft, but large areas which are always lit still wear out. Less light helps
most: a dark design, a low brightness, dimming and switching off.
:::

## Quick start

```cpp
#include "head/SSD1306.h"
#include "head/burnin_guard.h"
#include "dc.h"

static vic::head::SSD1306<128, 64>            oled(reinterpret_cast<vic::io::handle_type>(0x3C));
static vic::head::burnin_guard<128, 64, 2, 2> guard(oled);    // border of 2 pixels

int main()
{
  guard.init();                   // also inits the display
  vic::dc dc(guard);              // draw on the guard, not on oled
  dc.set_color(vic::color::white);
  dc.rectangle({ 0, 0, 124, 60 });

  for (;;) {
    vic::io::delay(1000U);
    guard.step();                 // once per second
    // on a touch or key: guard.wake();
  }
}
```

With the default configuration the picture moves by one pixel per minute, and the display is dimmed after 5 minutes without `wake()`.

## Template parameters and constructor

```cpp
template<std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y,
         std::uint16_t Border_X = 2U, std::uint16_t Border_Y = 2U,
         std::uint16_t Wear_Cell = 0U>
class burnin_guard;

burnin_guard(drv& head, const config_type& config = config_type());
```

| Parameter | Default | Meaning |
|---|---|---|
| `Screen_Size_X`, `Screen_Size_Y` | | size of the display, must match the bound head |
| `Border_X` | 2 | pixels at the left and at the right which the picture can move into, 0 = no horizontal shift |
| `Border_Y` | 2 | the same for top and bottom |
| `Wear_Cell` | 0 | cell size of the wear map in pixels, 0 = no wear map |
| `head` | | the bound head, it must be constructed before the guard |

The guard takes 100 bytes of RAM on a 32 bit CPU. The wear map comes on top, see [below](#wear-map).

## Border

The application gets a screen which is smaller than the display by the border on every side: 124 x 60 pixels on a 128 x 64
display with a border of 2. `screen_width()`, `screen_height()` and the constants `width` and `height` are this smaller screen,
so widgets and a [layout](/vic/reference/layout/) fit without any change. Coordinates start at `{ 0, 0 }` as usual.

The picture is shifted by up to the border to each side. So nothing is ever cut off, and nothing wraps around at the edge. The
border has the color of the last `cls()`.

A shift goes one pixel in one direction. The path covers all positions row by row and goes the same way back, all positions are
used equally: 25 positions with a border of 2, that is 50 minutes for one round.

## How the picture is shifted

The guard uses the cheapest way that the display offers, for each direction on its own:

1. **`set_offset()`**: the display controller shifts the picture with a command. After it the guard calls `present()`, so the heads which always send their
   whole framebuffer (`SSD1306`, `SSD1322`) send it once more.
2. **`move()`**: the guard adds an offset to all drawing and moves the picture in the memory of the head. This needs a head that can
   read its pixels back, as all heads with an own framebuffer.
3. **Redraw**: the guard adds the offset, clears the display and calls your redraw handler, which draws the complete screen.
4. Without a redraw handler such a display is not shifted in this direction.

| Display | Up / down | Left / right |
|---|---|---|
| `SSD1306`, `SSD1309`, `SH1106` with 64 rows, `SSD1327` with 128 rows | `set_offset()` | `move()` in the framebuffer of the head |
| `SSD1306`, `SSD1309`, `SH1106` with fewer rows, `SSD1322` 256 x 64, `AMOLED` | `move()` | `move()` |
| `SSD1322` with 128 rows | `set_offset()` | `move()` |
| `SSD1306` head with an SH1107, 128 x 128 | `move()` | `set_offset()` |
| `SSD1306` head with an SH1107, narrower panels like 64 x 128 | `move()` | `move()` |
| `SSD1331` with 64 rows, `SSD1351` with 128 rows, on SPI | `set_offset()` | redraw handler |
| any display with a [`framebuffer`](/vic/heads/framebuffer/) head behind the guard | `set_offset()` | `set_offset()` |

With 90 / 270 degree orientations the directions change places. `init()` finds out if the display can read its pixels back. A redraw handler:

```cpp
typedef vic::head::burnin_guard<128, 128, 2, 2> guard_type;

void draw_screen(guard_type& guard, void*)
{
  vic::dc dc(guard);
  dc.set_color(vic::color::white);
  dc.rectangle({ 0, 0, 124, 124 });
  // ... the complete screen
}

guard.set_redraw_handler(draw_screen);
```

## Stages

| Stage | When | Display |
|---|---|---|
| `stage_normal` | after `init()` and `wake()` | `brightness` |
| `stage_dim` | `dim_after` steps without `wake()` | `brightness_dim` |
| `stage_off` | `off_after` steps without `wake()` | off, `display_enable(false)` |

The stages use `display_brightness()` and `display_enable()` of the bound head. A head without one of them stays as it is in this stage, then only
the stage handler can clear the screen.

Drawing goes on in every stage. The stage handler is called after every change, but not by `init()`, which goes back to
`stage_normal` as well. Use it for a screen saver:

```cpp
typedef vic::head::burnin_guard<128, 64, 2, 2> guard_type;

void on_stage(guard_type& guard, guard_type::stage_type stage, void*)
{
  vic::dc dc(guard);
  if (stage == guard_type::stage_dim) {
    dc.cls();                               // screen saver: a small picture instead of the whole screen
    dc.set_color(vic::color::white);
    dc.circle({ 62, 30 }, 5U);
  }
  if (stage == guard_type::stage_normal) {
    dc.cls();
    dc.set_color(vic::color::white);
    dc.rectangle({ 0, 0, 124, 60 });        // the normal screen
  }
}

guard.set_stage_handler(on_stage);
```

A display that was off is switched on after the handler has drawn, so the old picture is never visible. The drawing of the
rest of the application should look at `guard.stage()`, otherwise it draws over the screen saver. The redraw handler is
called in the dimmed stage as well.

By default only `wake()` leads back to the normal stage, so a clock that draws every second doesn't keep the display bright. With
`wake_on_draw` every visible drawing of the application is a `wake()` too; the drawing of the handlers is not.

## Configuration

All times are counts of `step()` calls, so the guard needs no clock. The defaults fit to one call per second.

| `config_type` | Default | Meaning |
|---|---|---|
| `shift_interval` | 60 | steps between two shifts, 0 = no shift |
| `dim_after` | 300 | steps without `wake()` until the display is dimmed, 0 = never |
| `off_after` | 0 | steps without `wake()` until the display is switched off, 0 = never |
| `brightness` | 128 | normal brightness, set by `init()` |
| `brightness_dim` | 16 | brightness of the dimmed display, never brighter than the normal one |
| `wake_on_draw` | `false` | drawing of the application wakes the display |

```cpp
guard_type::config_type config;
config.dim_after = 120U;            // 2 minutes
config.off_after = 1800U;           // half an hour
static guard_type guard(oled, config);
```

:::caution
`init()` sets the brightness of the display to `brightness`, also if it is not dimmed later. How dark `brightness_dim` really looks depends
on the panel, try it out.
:::

## Wear map

With `Wear_Cell` the guard counts how much every cell of the display was lit. This tells you which part of the design wears
out the display and how much a change of the design helps.

```cpp
typedef vic::head::burnin_guard<128, 64, 2, 2, 8> guard_type;     // cells of 8 x 8 pixels: 16 x 8 counters, 512 bytes
```

Every `step()` reads one pixel of each cell, the next step reads another one. After `Wear_Cell * Wear_Cell` steps all pixels were read
once. The wear of a pixel is its light (the square of its brightest color, so blue counts like white) times the brightness of the
display, counted at the real position on the panel, with the shift. The cell of one pixel is exact, but takes 4 bytes per pixel and reads the
whole display in every step.

| Function | Meaning |
|---|---|
| `wear(column, row)` | counter of a cell, 0 outside of the map |
| `wear_max()` | the highest counter |
| `wear_columns()`, `wear_rows()` | size of the map in cells |
| `wear_data()`, `wear_size()` | all counters row by row, their size in bytes |

A white cell with maximum brightness counts about 16 per step. With a step per second a counter lasts for more than 8 years, then it stops at its
maximum. The counters start at 0 after a reset. To follow the display over its life time, store them now and then and
restore them at the start:

```cpp
std::memcpy(guard.wear_data(), stored, guard.wear_size());        // after a reset
std::memcpy(stored, guard.wear_data(), guard.wear_size());        // e.g. once per day
```

:::note
The wear map needs a display that can read its pixels back or a `framebuffer` head behind the guard. It stays 0 on others.
The counters are an estimate to compare areas and designs, not a measurement of the panel.
:::

## Functions

| Function | Meaning |
|---|---|
| `step()` | one time step: shift, stages and wear map. Not from an interrupt and not while a `present_lock()` is held |
| `wake()` | somebody uses the display: back to `stage_normal`, the times start again |
| `stage()` | current stage |
| `shift()` | current shift of the picture in pixels, right and down are positive |
| `set_stage_handler(handler, arg)` | function called after every change of the stage, not by `init()` |
| `set_redraw_handler(handler, arg)` | function which draws the complete screen after a shift, only called on displays that need it |
| `display_enable(bool)` | off by the application has priority: `wake()` doesn't switch the display on then. A display that is off because of its stage needs `wake()` |
| `display_brightness(level)` | sets `brightness`, the dimmed stage keeps its level |
| `display_contrast(level)` | goes to the display. Not for the `SSD1306` and `SSD1327`, contrast and brightness are the same register there |

`set_offset()` returns `false`, the guard needs it for itself.

## With other heads

- **`framebuffer` behind the guard** (`guard(fb)`, `fb(oled)`): any display is shifted in both directions without a redraw handler, and
  the wear map always works. After a shift that the display can't do itself, the whole picture is sent again.
- **`framebuffer` in front of the guard** (`fb(guard)`, `fb` with the smaller size): works too, the guard behaves as without it.
- **[`multihead`](/vic/heads/multihead/)**: a guard per display always works. One guard in front of the multihead moves the picture only if all of its
  displays can read their pixels back and there is no gap between them. With a write only display in the wall it needs the redraw handler. Displays with less than
  8 pixels in a direction are not recognized.
- **Text displays**: text goes through unchanged. They can't shift, so set both borders to 0. The [`HD44780`](/vic/heads/hd44780/) head can be switched off
  (`off_after`), but not dimmed. The [`BA6x`](/vic/heads/ba6x/) VFD head has neither, use the stage handler to clear the text there.

## Example

`demo/demo_burnin.cpp` is the program of the recording above, see [Burn-in protection](/vic/examples/burn-in/).
`demo/heads/burnin_guard.cpp` prints what the guard sends to an SSD1306.

Not tested with a real display yet: the tests compare the picture in models of the SSD1306, SSD1327 and CO5300 controllers at every shift position.
