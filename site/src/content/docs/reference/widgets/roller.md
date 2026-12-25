---
title: roller
description: A vertical value wheel with the selection in the center slot, for options, numeric ranges, dates and times, operated by touch or a knob.
sidebar:
  order: 13.7
---

`roller` is a vertical value wheel: an odd number of slots, the center slot shows the selected option in the sel
colors, the slots above and below show the previous and the next options, optionally faded toward the background by
their distance. It is the picker for hours and minutes, dates and enumerated settings: a few rollers side by side make
a date or time picker. The roller holds no option data, it asks a source for every slot it draws: a const array of
texts, a numeric range (with decimals and leading zeros) or a callback of the application. It works with touch, with
a rotary knob or buttons, and on monochrome displays. It needs no tick: every change is one delta draw of the slots
whose text changed.

![roller widget: a date picker operated by touch and a time picker operated by a knob](/vic/media/demo_widget_page10.png)

## Header

```cpp
#include "widget/roller.h"
```

## Example

![roller example](/vic/widgets/roller.png)

```cpp
#include "widget/roller.h"
#include "font/Montserrat_16_aa4.h"

static vic::font::Montserrat_16_aa4 font;
typedef vic::widget::roller roller_type;

static const char* const months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
roller_type::config_type cfg = { { 10, 24, 70, 146 }, &font, 24U, 5U,     // rect, font, line_height, visible
                                 true, true,                              // wrap, fade
                                 vic::color::white, vic::color::black,    // color_text, color_bg
                                 vic::color::white, vic::color::blue,     // color_sel_text, color_sel_bg
                                 vic::color::none };                      // color_border
roller_type month(_head, cfg);

void on_month(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)v; (void)ev; (void)arg;
  const std::uint16_t m = static_cast<roller_type&>(w).get_selected();   // 0 = Jan
  (void)m;
}

month.init();
month.set_options(months, 12U);
month.set_selected(11U);                       // Dec
month.set_event_handler(on_month, nullptr);
```

A numeric range, the minutes "00" to "59" (`get_value()` returns the value), and a source callback:

```cpp
minute.set_range(0, 59, 1, 0U, 2U);            // lower, upper, step, decimals, digits (leading zeros)
minute.set_value(30);

const char* station_option(std::uint16_t index, char* buf, void* arg)
{
  (void)buf; (void)arg;
  return station[index].name;                  // or format into buf (VIC_WIDGET_ROLLER_TEXT chars) and return buf
}
radio.set_source(station_count, station_option);
```

The callback is called right before a slot is drawn, the returned text must stay valid until the next call.

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Widget rect (right/bottom exclusive) |
| `font` | `const font::font_type*` | Font, must stay valid |
| `line_height` | `std::uint8_t` | Slot height, 0 for the font height + 4 |
| `visible` | `std::uint8_t` | Number of slots, odd (an even number is rounded down), 0 for as many as fit into the rect |
| `wrap` | `bool` | Infinite wheel: the last option is followed by the first, else the slots beyond the ends stay empty |
| `fade` | `bool` | The outer slots show `color_text` faded toward `color_bg` by their distance to the center |
| `color_text` | `color::value_type` | Text and focus frame color |
| `color_bg` | `color::value_type` | Background color |
| `color_sel_text` | `color::value_type` | Text color of the center slot |
| `color_sel_bg` | `color::value_type` | Background color of the center slot |
| `color_border` | `color::value_type` | Border color, `color::none` for no border |

Inside the border (if any) the roller keeps a one pixel frame for the focus. The slots are vertically centered in the
rect, the texts are centered in their slot. `visible` is limited to the slots which fit into the rect. A monochrome
display uses white and black with `fade` off, e.g. an inverted center slot.

The checksums for the delta drawing are kept for `VIC_WIDGET_ROLLER_SLOTS` (default 9) slots, slots beyond are
always redrawn. `VIC_WIDGET_ROLLER_TEXT` (default 24) is the size of the text buffer given to the source.

## Member functions

### Constructor

```cpp
roller(drv& head, const config_type& config);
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

### set_options / set_range / set_source

```cpp
void set_options(const char* const* options, std::uint16_t count);
void set_range(std::int16_t lower, std::int16_t upper, std::int16_t step, std::uint8_t decimals = 0U, std::uint8_t digits = 0U);
void set_source(std::uint16_t count, option_cb_type option_cb, void* arg = nullptr);

typedef const char* (*option_cb_type)(std::uint16_t index, char* buf, void* arg);
```

Set the options and redraw, the first option is selected. `set_options()` takes an array of UTF-8 texts, which is not
copied and must stay valid. `set_range()` makes the values from `lower` up to `upper` in `step` the options, shown
with `decimals` decimal places (275 with 1 decimal is "27.5") and at least `digits` integer digits, filled with
leading zeros ("07"). `set_source()` takes a callback which returns the text of an option by its index, `buf` is a
buffer of `VIC_WIDGET_ROLLER_TEXT` chars for a formatted text.

### get_count

```cpp
std::uint16_t get_count() const;
```

Returns the number of options.

### set_selected / get_selected

```cpp
void set_selected(std::uint16_t index);
std::uint16_t get_selected() const;
```

Select an option (clamped to the options). Only the slots whose text changes are drawn.

### set_value / get_value

```cpp
void set_value(std::int16_t value);
std::int16_t get_value() const;
```

The value of a `set_range()` roller: `set_value()` selects the option of the value, rounded to the nearest step and
clamped to the range, `get_value()` returns the value of the selected option. For the other sources `get_value()`
returns the selected index.

### refresh

```cpp
void refresh();
```

Ask the source for the options again and draw only the slots which changed, e.g. after the application data of a
`set_source()` roller changed.

### place

```cpp
void place(const rect_type& rect);
```

Give the widget its place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part. It sets `rect`, the number
of slots follows the new height like at the construction, the slot height stays. A slot which is higher than the
place is cut at its edges. Nothing is drawn, `init()` draws the widget there.

| Parameter | Description |
|---|---|
| `rect` | The new place of the widget |

### redraw

```cpp
void redraw();
```

Redraw the control: border, focus frame and all slots.

## Events

The hit area is `rect`. The handler is called after every event, it reads `get_selected()` or `get_value()`.

| Event | Reaction |
|---|---|
| `event_down` | The first one starts a drag, every following one (the finger moved) selects one option per `line_height` of the finger travel: dragging up selects the next options, dragging down the previous ones, clamped at the ends unless `wrap` is set |
| `event_up` | Ends a drag |
| `event_tap` | On an outer slot selects its option, on the center slot or an empty slot nothing changes |

See [input routing](/vic/reference/widgets/#input-routing).

## Focus

With `base::focus()` (see [focus and buttons](/vic/reference/widgets/#focus-and-buttons)) the focused roller is drawn
with a frame in `color_text`. `event_next` selects the next option and wraps from the last to the first, so NEXT
alone reaches every option, `event_prev` selects the previous option and stops at the first unless `wrap` is set.
ENTER (`event_tap`, `event_long_tap`) accepts the option: the handler gets the tap and the focus moves on, so a knob
walks through the rollers of a date or time picker.
