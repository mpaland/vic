---
title: signal
description: The strength of a radio signal from 0 to 100 %, as the fan of a WiFi connection or the bars of a cell phone.
sidebar:
  order: 13.9
---

`signal` shows how strong a radio signal is, like the status bar of a phone: a dot with arcs above it for a WiFi
connection, or ascending bars for a cell network. The level goes from 0 (no signal) to 100 %. The elements which are not
lit are drawn in a dark color, so the complete symbol stays visible.

## Header

```cpp
#include "widget/signal.h"
```

## Example

![signal example](/vic/widgets/signal.png)

```cpp
#include "widget/signal.h"

vic::widget::signal::config_type cfg = { { 4, 4 }, 34U, 24U, vic::widget::signal::wifi,
                                         4U,                            // the dot and three arcs
                                         vic::color::white,             // lit
                                         vic::color::gray04,            // not lit: dark gray
                                         vic::color::black };           // background
vic::widget::signal wlan(_head, cfg);
wlan.anti_aliasing_enable();
wlan.init();
wlan.set_level(57U);                                                    // three elements

// the bars of a cell phone
vic::widget::signal::config_type bar_cfg = { { 50, 4 }, 30U, 24U, vic::widget::signal::cell, 5U,
                                             vic::color::green, vic::color::argb(0x00U, 0x40U, 0x00U), vic::color::black };
vic::widget::signal bars(_head, bar_cfg);
bars.init();
bars.set_level(75U);
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `origin` | `vertex_type` | Origin, always the left/top corner of the widget |
| `x_size` | `std::uint16_t` | Size of the box in x direction |
| `y_size` | `std::uint16_t` | Size of the box in y direction |
| `symbol` | `symbol_type` | `wifi`: a dot and arcs, `cell`: ascending bars |
| `segment_count` | `std::uint8_t` | Number of elements: the dot and the arcs, or the bars. 4 is the usual symbol |
| `color_on` | `color::value_type` | Color of the lit elements |
| `color_off` | `color::value_type` | Color of the elements which are not lit, usually a dark one (`gray04` to a white `color_on`), `color::none` doesn't draw them |
| `color_bg` | `color::value_type` | Background color of the box, `color::none` leaves it untouched |

The WiFi fan opens by 90 degrees, so it is about 1.4 times as wide as it is high. It is centered in the box, the
smaller side of the box sets its size. Four elements are readable from 16 x 12 pixels on. The bars fill the box,
the last one is as high as the box.

Any level above 0 lights at least one element, only level 0 lights none. The initial level is 0.

With `color_off` and `color_bg` both set to `color::none` a falling level is not erased, use it only on a level which is
drawn once.

## Member functions

### Constructor

```cpp
signal(drv& head, const config_type& config);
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

### set_level

```cpp
void set_level(std::uint8_t level);
```

Set the level. Nothing is drawn if the same number of elements is lit as before, else only the changed elements are
drawn. With anti aliasing, or without a `color_off`, the complete symbol is drawn again.

| Parameter | Description |
|---|---|
| `level` | New level in percent, 0 is no signal, 100 is full, bigger values are clamped to 100 |

### get_level

```cpp
std::uint8_t get_level() const;
```

Returns the actual level in percent.

### get_lit

```cpp
std::uint8_t get_lit() const;
```

Returns the number of lit elements, 0 to `segment_count`.

### set_color

```cpp
void set_color(color::value_type color);
```

Set a new color of the lit elements and redraw.

### anti_aliasing_enable

```cpp
void anti_aliasing_enable(bool enable = true);
```

Enable anti aliasing. It smooths the arcs, the bars don't need it. The symbol is then completely redrawn on every change.

### place

```cpp
void place(const rect_type& rect);
```

Give the widget its place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part: `origin`, `x_size` and
`y_size` are set to the rect, the symbol takes its size from this box. Nothing is drawn, `init()` draws the widget
there.

| Parameter | Description |
|---|---|
| `rect` | The new place of the widget |

### redraw

```cpp
void redraw();
```

Redraw the control.

## Events

The hit area is the box. `signal` has no own event reaction, an event handler set with `set_event_handler()` is
called. See [input routing](/vic/reference/widgets/#input-routing).
