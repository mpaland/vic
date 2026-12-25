---
title: canvas
description: An area the application draws itself, with a view which scales the drawing into it.
sidebar:
  order: 5.2
---

`canvas` is an area which the application draws itself, as a widget: it has a place, it can be hidden, and it takes
touch events like every widget. Its [view](/vic/reference/layout/#drawings-that-scale) maps a drawing which is made
for an area of a fixed size into the widget, whatever size the widget has. So a drawing of lines and discs scales with
the box a [layout](/vic/reference/layout/) gives it.

## Header

```cpp
#include "widget/canvas.h"
```

## Example

![canvas example](/vic/widgets/canvas.png)

```cpp
#include "widget/canvas.h"

// a record, made for an area of 128 x 128
static void draw_record(vic::widget::canvas& widget, vic::dc& dc, const vic::layout::view& v, void* arg)
{
  (void)widget; (void)arg;
  dc.anti_aliasing_enable();
  dc.set_color(vic::color::gray02);
  dc.disc({ v.x(64), v.y(64) }, static_cast<std::uint16_t>(v.len(60)));     // the record
  dc.set_color(vic::color::gray04);
  dc.circle({ v.x(64), v.y(64) }, static_cast<std::uint16_t>(v.len(46)));   // grooves
  dc.circle({ v.x(64), v.y(64) }, static_cast<std::uint16_t>(v.len(34)));
  dc.set_color(vic::color::red);
  dc.disc({ v.x(64), v.y(64) }, static_cast<std::uint16_t>(v.len(18)));     // the label
  dc.set_color(vic::color::black);
  dc.disc({ v.x(64), v.y(64) }, static_cast<std::uint16_t>(v.len(3)));      // the hole
}

// small
vic::widget::canvas::config_type cfg = { { 10, 10, 60, 60 }, 128, 128, 4U, vic::color::black, vic::color::gray08 };
vic::widget::canvas small(_head, cfg);
small.set_draw_handler(draw_record);
small.init();

// the same drawing in a bigger and wider area
vic::widget::canvas::config_type big_cfg = { { 70, 10, 210, 110 }, 128, 128, 4U, vic::color::black, vic::color::gray08 };
vic::widget::canvas big(_head, big_cfg);
big.set_draw_handler(draw_record);
big.init();
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Area of the widget, the border (if any) is part of it |
| `design_w` | `std::int16_t` | Width of the area the drawing is made for, in its own units. 0 takes the pixels of the widget |
| `design_h` | `std::int16_t` | Height of that area |
| `radius` | `std::uint8_t` | Corner radius of background and border, 0 for sharp corners |
| `color_bg` | `color::value_type` | Background color, `color::none` leaves the background untouched |
| `color_border` | `color::value_type` | Border color, `color::none` for no border |

The view fits the area of `design_w` x `design_h` into the widget (inside the border) with one scale for both
directions and centers it, so the drawing keeps its shape. With 0 x 0 one unit of the view is one pixel and `v.x(0)`,
`v.y(0)` is the left top of the widget. vic has no clip rectangle: the drawing stays inside the area it is made for
by itself.

## Member functions

### Constructor

```cpp
canvas(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration params |

### init

```cpp
virtual void init() final;
```

Draw the widget, see `redraw()`.

### set_draw_handler

```cpp
typedef void (*draw_handler_type)(canvas& widget, dc& context, const layout::view& view, void* arg);

void set_draw_handler(draw_handler_type handler, void* arg = nullptr);
```

Set the draw handler. `init()` and `redraw()` call it with the drawing context of the widget and its view. Nothing is
drawn by this call.

| Parameter | Description |
|---|---|
| `handler` | Handler function, `nullptr` for none |
| `arg` | Argument passed to the handler |

### view

```cpp
layout::view view() const;
```

Returns the view of the widget: `x()`, `y()` and `len()` turn the units of the drawing into pixels, see
[view](/vic/reference/layout/#view). An animation draws with it between two `redraw()` calls.

### rect

```cpp
const rect_type& rect() const;
```

Returns the area of the widget.

### place

```cpp
void place(const rect_type& area);
```

Give the widget a new area, e.g. the box of a [layout](/vic/reference/layout/#widgets) part, or of a layout box as
its backdrop. The corner radius is limited to half of the smaller side of the area. Nothing is drawn, `init()` draws
the widget there.

| Parameter | Description |
|---|---|
| `area` | The new rect of the widget |

### redraw

```cpp
void redraw();
```

Redraw the control: the background (`color_bg`), the border, then the draw handler. A hidden widget
(`show(false)`) draws nothing and does not call the handler.

## Events

The hit area is `rect`. `canvas` has no own event reaction, an event handler set with `set_event_handler()` is
called, e.g. for a tap on the drawing. See [input routing](/vic/reference/widgets/#input-routing).
