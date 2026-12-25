---
title: list
description: A scrollable list of rows with a selection, check and radio marks, right aligned values and a scrollbar.
sidebar:
  order: 12.5
---

`list` displays a scrollable list of rows with a selection. A row is a text, an optional right aligned value and an
optional check or radio mark, also right aligned, so all texts start at the left. The list holds no row data: it asks a source callback for every row it draws, so the
rows can come from a const array, from a [menu](/vic/reference/widgets/menu/) or straight from the application data.
The list has no logic of its own, it shows a selection and reports taps and ENTER to its handler. It works with touch
and with buttons, and on monochrome displays.

## Header

```cpp
#include "widget/list.h"
```

## Example

![list example](/vic/widgets/list.png)

```cpp
#include "widget/list.h"
#include "font/LCD_6x8.h"

static vic::font::LCD_6x8 font;
typedef vic::widget::list list_type;

// rows from a const array: text, value and mark
static const list_type::row_type rows[] = {
  { "Brightness", "80 %",  list_type::MARK_NONE },
  { "Dark mode",  nullptr, list_type::MARK_CHECK_ON },
  { "Sound",      nullptr, list_type::MARK_CHECK_OFF },
  { "Blue",       nullptr, list_type::MARK_RADIO_ON },
  { "Green",      nullptr, list_type::MARK_RADIO_OFF }
};
list_type::config_type cfg = { { 0, 0, 128, 64 }, &font, 0U, 3U,
                               vic::color::white, vic::color::black,      // color_text, color_bg
                               vic::color::black, vic::color::white,      // color_sel_text, color_sel_bg
                               vic::color::none };                        // color_border
list_type lst(_head, cfg);

void on_list(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v; (void)arg;
  if (ev == vic::widget::event_tap) {
    // lst.get_selected() is the tapped row
  }
}

lst.init();
lst.set_rows(rows, 5U);
lst.set_event_handler(on_list, nullptr);
```

Rows from the application data, e.g. live sensor values:

```cpp
void sensor_row(std::uint16_t index, list_type::row_type& row, void* arg)
{
  static char value[8];
  format_temp(value, sensor[index]);          // the application formats the value
  row.text  = sensor_name[index];
  row.value = value;
  row.mark  = alarm[index] ? list_type::MARK_CHECK_ON : list_type::MARK_NONE;
}

lst.set_source(24U, sensor_row);
// later, after new values:
lst.refresh();                                // draws only the rows which changed
```

The callback is called right before a row is drawn (and for its checksum), so a static buffer for the text or value
is fine.

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Widget rect (right/bottom exclusive) |
| `font` | `const font::font_type*` | Font, must stay valid |
| `line_height` | `std::uint8_t` | Row height, 0 for the font height + 2 |
| `scrollbar` | `std::uint8_t` | Scrollbar width at the right side, 0 for none |
| `color_text` | `color::value_type` | Text, mark, scrollbar and focus frame color |
| `color_bg` | `color::value_type` | Background color |
| `color_sel_text` | `color::value_type` | Text color of the selected row |
| `color_sel_bg` | `color::value_type` | Background color of the selected row |
| `color_border` | `color::value_type` | Border color, `color::none` for no border |

Inside the border (if any) the list keeps a one pixel frame for the focus. The marks are drawn with primitives in the
font height at the right side (a value goes left of it): a check box (empty / with an inner box) and a radio circle
(empty / with a disc). A monochrome display
uses white and black, e.g. an inverted selected row as in the example.

## Rows

```cpp
typedef struct tag_row_type {
  const char*   text;     // UTF-8 text, nullptr for none
  const char*   value;    // UTF-8 value, right aligned, nullptr for none
  std::uint8_t  mark;     // MARK_NONE, MARK_CHECK_OFF, MARK_CHECK_ON, MARK_RADIO_OFF, MARK_RADIO_ON
} row_type;

typedef void (*row_cb_type)(std::uint16_t index, row_type& row, void* arg);
```

## Member functions

### Constructor

```cpp
list(drv& head, const config_type& config);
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

### set_source / set_rows

```cpp
void set_source(std::uint16_t count, row_cb_type row_cb, void* arg = nullptr);
void set_rows(const row_type* rows, std::uint16_t count);
```

Set the rows and redraw, the first row is selected and the edit mode ends. `set_source()` takes a callback which fills
a row by its index, `set_rows()` an array of rows, which is not copied and must stay valid.

### get_count

```cpp
std::uint16_t get_count() const;
```

Returns the number of rows.

### set_selected / get_selected

```cpp
void set_selected(std::uint16_t index);
std::uint16_t get_selected() const;
```

Select a row (clamped to the rows). The rows scroll to keep it visible. Only the old and the new row are drawn,
unless the list scrolls.

### get_first

```cpp
std::uint16_t get_first() const;
```

Returns the first visible row.

### row_at

```cpp
std::uint16_t row_at(vertex_type vertex) const;
```

Returns the row at a point, `list::NONE` if there is no row (e.g. on the scrollbar or below the last row).

### set_edit / is_edit

```cpp
void set_edit(bool edit);
bool is_edit() const;
```

Edit mode: the selected row is drawn normal with its value cell in the sel colors, the selection holds. NEXT / PREV
and taps don't move the selection, they are only reported to the handler, e.g. to change the value. The
[menu](/vic/reference/widgets/menu/) uses it for its value items.

### refresh

```cpp
void refresh();
```

Ask the source for the visible rows again and draw only the rows which changed. The list keeps a checksum of each
drawn visible row (text, value, mark, selection, edit mode), at most `VIC_WIDGET_LIST_ROWS` (default 16) rows, rows
beyond are always redrawn.

### place

```cpp
void place(const rect_type& rect);
```

Give the list a new rect, e.g. the box of a [layout](/vic/reference/layout/#widgets) part: `rect` is set, the rows
scroll to keep the selection visible in it. `line_height` and `scrollbar` stay, a rect which is lower than a row shows
no row. Nothing is drawn, `init()` draws the widget there.

| Parameter | Description |
|---|---|
| `rect` | The new rect of the widget |

### redraw

```cpp
void redraw();
```

Redraw the control: border, rows and scrollbar.

## Events

The hit area is `rect`.

| Event | Reaction |
|---|---|
| `event_down` | Selects the row under the finger, dragging over the top / bottom row scrolls |
| `event_up` | Ends a drag |
| `event_tap` / `event_long_tap` | Selects the row, reported to the handler |

In edit mode the selection holds and the events are only reported. See
[input routing](/vic/reference/widgets/#input-routing).

## Focus

With `base::focus()` (see [focus and buttons](/vic/reference/widgets/#focus-and-buttons)) the focused list is drawn
with a frame in `color_text`. It takes the focus at its first row (coming with `event_prev` at its last row).
`event_next` / `event_prev` move the selection, past the last / first row the focus passes to the next widget, a list
which is the only focusable widget wraps around. ENTER (`event_tap`, `event_long_tap`) is reported to the handler, the
focus stays. In edit mode NEXT / PREV are reported instead of moving the selection.
