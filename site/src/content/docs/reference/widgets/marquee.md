---
title: marquee
description: A line of text which runs through a fixed cell, e.g. on a LED matrix.
sidebar:
  order: 12.6
---

`marquee` is a line of text which runs through a fixed cell: a message on a LED matrix, a news ticker or a title which
is too long for its place. Every `step()` moves it by a number of pixels and draws only the pixels which change.

![marquee widget: a text on a LED matrix, a ticker with a gap, single messages and a title which goes back and forth](/vic/media/demo_widget_page13.png)

## Header

```cpp
#include "widget/marquee.h"
```

## Example

![marquee example](/vic/widgets/marquee.png)

```cpp
#include "widget/marquee.h"
#include "font/LCD_6x8.h"
#include "font/Montserrat_16_aa4.h"

static vic::font::LCD_6x8           font_matrix;
static vic::font::Montserrat_16_aa4 font_ticker;

// a LED matrix out of eight 8 x 8 modules
vic::widget::marquee::config_type cfg = { { 0, 0 }, 64U, 8U, &font_matrix,
                                          1,                    // one pixel per step to the left
                                          true,                 // restart when the text has left
                                          0U,                   // gap: the width of the cell
                                          vic::color::red, vic::color::black };
vic::widget::marquee matrix(_head, cfg);
matrix.init();
matrix.set_text("Next stop: Central Station");

// a ticker, the text follows itself with a gap of 40 pixels
vic::widget::marquee::config_type news_cfg = { { 0, 16 }, 160U, 20U, &font_ticker, 1, true, 40U,
                                               vic::color::white, vic::color::darkblue };
vic::widget::marquee news(_head, news_cfg);
news.init();
news.set_text("Line 4: \aFFFF00delayed\aFFFFFF by 5 min");

for (;;) {
  matrix.step();
  news.step();
  vic::io::delay(40U);          // 25 pixels per second
}
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `origin` | `vertex_type` | Origin (left/top) |
| `x_size` | `std::uint16_t` | X size of the cell |
| `y_size` | `std::uint16_t` | Y size of the cell |
| `font` | `const font::font_type*` | Font, must stay valid during the lifetime of the widget |
| `step` | `std::int16_t` | Movement per `step()` in pixels, positive is to the left, negative to the right, 0 stands still |
| `loop` | `bool` | `true`: the text restarts when it has left the cell. `false`: it runs once, then the cell stays empty |
| `gap` | `std::uint16_t` | Space between the text and its repetition in pixels, 0 takes the width of the cell. Only used with `loop` |
| `color_text` | `color::value_type` | Text color |
| `color_bg` | `color::value_type` | Background color, it has to be opaque |

The text is vertically centered in the cell and clipped to it, also if the font is higher than the cell. Inline color
escapes (`"\aRRGGBB"`) are supported.

### Speed

The widget has no timer, the application calls `step()` in a fixed interval:

speed in pixels per second = `step` * 1000 / interval in ms

| `step` | Interval | Speed | Time to cross 32 pixels |
|---|---|---|---|
| 1 | 60 ms | 17 pixels/s | 1.9 s |
| 1 | 40 ms | 25 pixels/s | 1.3 s |
| 1 | 25 ms | 40 pixels/s | 0.8 s |
| 2 | 40 ms | 50 pixels/s | 0.6 s |

One pixel per step runs smoothest. On a LED matrix change the interval rather than the step, as jumps of two pixels
are visible there.

### Loop and gap

With `loop` and a `gap` of 0 the text comes in again when it has left the cell completely. With a `gap` which is
smaller than the cell the next copy already follows while the text is still leaving, like an endless band.

Without `loop` the text runs through the cell once. `step()` returns `true` when the text has left, so the next message
can be set there:

```cpp
if (matrix.step()) {
  matrix.set_text(next_message());
}
```

This works with `loop` too. Take a `gap` of 0 then, with a smaller one the next copy is already visible and vanishes.

### Position

The position is the number of pixels the text is shifted to the left:

| Position | Look |
|---|---|
| `-x_size` | The text is just outside of the right edge |
| `0` | The start of the text is at the left edge of the cell |
| `get_width()` | The text has just left the cell at the left |

A new text starts outside of the cell and comes in with the next steps: at the right edge, or at the left one if `step`
is negative.

### Drawing

A step draws only the pixels which change. A restart, or a step of more than 8 pixels, draws all rows of the text. In
both cases every pixel is written once in its final color, so nothing flickers on a display without a frame buffer.
The head doesn't need to read its pixels back, also with anti aliased fonts. The text is rendered in tiles of
16 x 8 pixels, which takes about 600 byte of stack.

## Member functions

### Constructor

```cpp
marquee(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration params |

### init

```cpp
virtual void init() final;
```

Draw the widget.

### set_text

```cpp
void set_text(const char* utf8);
```

Set a new text. It starts outside of the cell, use `set_pos(0)` to show it at once.

| Parameter | Description |
|---|---|
| `utf8` | Zero terminated UTF-8 text, `nullptr` for none |

The text is not copied, so it has no length limit in bytes (its width is limited to 32767 pixels), but it must stay
valid. Call `redraw()` after its content was changed.

### start

```cpp
void start();
```

Start the text again: it is outside of the cell and comes in with the next steps.

### step

```cpp
bool step();
```

Move the text by the configured step. Call it periodically, e.g. every 40 ms.

Returns `true` if the text has left the cell. With `loop` it restarts then. Without `loop` the cell stays empty, and
every further call returns `true`.

### set_pos

```cpp
void set_pos(std::int16_t pos);
```

Set the [position](#position) of the text.

| Parameter | Description |
|---|---|
| `pos` | Pixels the text is shifted to the left, negative values move it to the right |

### get_pos

```cpp
std::int16_t get_pos() const;
```

Returns the position of the text.

### get_width

```cpp
std::uint16_t get_width() const;
```

Returns the width of the text in pixels, 0 without a text.

### set_step

```cpp
void set_step(std::int16_t step);
```

Set the movement per `step()`, the speed.

| Parameter | Description |
|---|---|
| `step` | Pixels per `step()`, positive is to the left, negative to the right, 0 stands still |

### set_loop

```cpp
void set_loop(bool loop);
```

Switch the loop on or off. Off lets the text leave the cell a last time.

| Parameter | Description |
|---|---|
| `loop` | `true` if the text restarts when it has left the cell |

### set_color

```cpp
void set_color(color::value_type color);
```

Set a new text color and redraw.

### place

```cpp
void place(const rect_type& rect);
```

Give the widget its place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part: `origin`, `x_size` and
`y_size` are set. The text starts again. Nothing is drawn, `init()` draws the widget there.

| Parameter | Description |
|---|---|
| `rect` | The new place of the widget |

### redraw

```cpp
void redraw();
```

Redraw the control. The text is measured again, so this also takes over a changed content of the text.

## Events

The hit area is the cell. `marquee` has no own event reaction, an event handler set with `set_event_handler()` is
called. See [input routing](/vic/reference/widgets/#input-routing).
