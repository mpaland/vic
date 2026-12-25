---
title: led
description: A round or square indicator with an on and an off color.
sidebar:
  order: 12
---

`led` is a round or square indicator with an on and an off color.

## Header

```cpp
#include "widget/led.h"
```

## Example

![led example](/vic/widgets/led.png)

```cpp
#include "widget/led.h"

// round and anti aliased: on
vic::widget::led::config_type cfg = { { 10, 10 }, 6U, vic::widget::led::shape_round,
                                      vic::color::green, vic::color::darkgreen, vic::color::gray08 };
vic::widget::led run(_head, cfg);
run.anti_aliasing_enable();
run.init();
run.set_state(true);

// round: off
vic::widget::led::config_type err_cfg = { { 30, 10 }, 6U, vic::widget::led::shape_round,
                                          vic::color::red, vic::color::darkred, vic::color::gray08 };
vic::widget::led err(_head, err_cfg);
err.anti_aliasing_enable();
err.init();

// square: toggled on
vic::widget::led::config_type warn_cfg = { { 50, 10 }, 6U, vic::widget::led::shape_square,
                                           vic::color::orange, vic::color::darkorange, vic::color::gray08 };
vic::widget::led warn(_head, warn_cfg);
warn.init();
warn.toggle();
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `center` | `vertex_type` | Center of the LED |
| `radius` | `std::uint8_t` | Radius (half size) of the LED |
| `shape` | `shape_type` | `shape_round` or `shape_square` |
| `color_on` | `color::value_type` | Color in on state |
| `color_off` | `color::value_type` | Color in off state |
| `color_border` | `color::value_type` | One pixel border color, `color::none` for no border |

A square LED is `2 * radius + 1` wide with slightly rounded corners (corner radius `radius / 3`). The initial state is
off.

## Member functions

### Constructor

```cpp
led(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration params |

### init

```cpp
virtual void init() final;
```

Draw the widget (off).

### set_state

```cpp
void set_state(bool on);
```

Set the LED state, redrawn only on change.

| Parameter | Description |
|---|---|
| `on` | True for on |

### toggle

```cpp
void toggle();
```

Toggle the LED state.

### is_on

```cpp
bool is_on() const;
```

Returns the LED state, true if on.

### set_color

```cpp
void set_color(color::value_type color_on, color::value_type color_off);
```

Set new on / off colors and redraw.

| Parameter | Description |
|---|---|
| `color_on` | New on color |
| `color_off` | New off color |

### anti_aliasing_enable

```cpp
void anti_aliasing_enable(bool enable = true);
```

Enable anti aliasing for the round shape and the border, default is off. The widget is redrawn.

| Parameter | Description |
|---|---|
| `enable` | True to enable anti aliasing |

### place

```cpp
void place(const rect_type& rect);
```

Give the widget its place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part: `center` is the center of
the rect and `radius` half its shorter side, so the LED is inside the rect. Nothing is drawn, `init()` draws the widget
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

The hit area is the bounding square (`2 * radius + 1`). `led` has no own event reaction, an event handler set with
`set_event_handler()` is called, so a LED can act as a simple button. See
[input routing](/vic/reference/widgets/#input-routing).
