---
title: editfield
description: A single line edit field, a display of a text and a cursor, with a mask for PINs.
sidebar:
  order: 7.3
---

`editfield` is a single line edit field: it displays a text and a cursor, nothing else. It has no keys, no keyboard
and no focus. An [editor](/vic/reference/widgets/editor/) connects it to an on-screen
[keyboard](/vic/reference/widgets/keyboard/), or the application edits it with the keys of any driver: `insert()`
inserts a char at the cursor, `erase()` deletes the char before it. A mask char shows a PIN or a password as `****`, `MASK_DOT` as
dots drawn in the middle of the line.
A text wider than the field scrolls, so the cursor always stays visible.

## Header

```cpp
#include "widget/editfield.h"
```

## Example

![editfield example](/vic/widgets/editfield.png)

```cpp
#include "widget/editfield.h"
#include "font/Montserrat_16_aa4.h"

static vic::font::Montserrat_16_aa4 font;

// a PIN field, at most 6 digits, shown as dots
vic::widget::editfield::config_type cfg = { { 10, 22, 96, 46 }, &font, 6U, vic::widget::editfield::MASK_DOT,
                                            vic::color::white, vic::color::black, vic::color::cyan, vic::color::gray08 };
vic::widget::editfield pin(_head, cfg);
pin.init();
pin.insert('4');
pin.insert('7');
pin.erase();            // "4"
pin.set_cursor(0U);
pin.insert('1');        // "14", the cursor is behind the '1'
pin.get_text();         // "14"
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Widget rect (right/bottom exclusive) |
| `font` | `const font::font_type*` | Font, must stay valid |
| `max_len` | `std::uint8_t` | Maximum text length in bytes (UTF-8), 0 or more than `VIC_WIDGET_EDITFIELD_LEN` for `VIC_WIDGET_EDITFIELD_LEN` |
| `mask` | `std::uint16_t` | Char shown instead of every char of the text, e.g. `'*'`, `MASK_DOT` for drawn dots, 0 to show the text |
| `color_text` | `color::value_type` | Text color |
| `color_bg` | `color::value_type` | Background color, must not be `color::none` |
| `color_cursor` | `color::value_type` | Cursor color |
| `color_border` | `color::value_type` | Border color, `color::none` for no border |

The text is copied into the widget. `VIC_WIDGET_EDITFIELD_LEN` (default 63) is the size of that buffer in bytes, define
it before the include to change it. The text is vertically centered with two pixels of padding left and right, the
cursor is a one pixel bar in front of the char at the cursor position.

Fonts place `'*'` near the top of the capitals, so it sits above the middle of the field. `MASK_DOT` doesn't use the
font: every char is a filled dot, about a third of the font height, centered on the cursor line, in any font.

## Member functions

### Constructor

```cpp
editfield(drv& head, const config_type& config);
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

### insert

```cpp
bool insert(std::uint16_t code);
```

Insert a printable char at the cursor, the cursor moves behind it. Returns false for a control code or if the text is
full (`max_len`, a char of two or three UTF-8 bytes needs room for all of them).

| Parameter | Description |
|---|---|
| `code` | Char in 16 bit UNICODE format |

### erase

```cpp
bool erase();
```

Delete the char before the cursor (all bytes of it). Returns false if the cursor is at the start.

### set_text

```cpp
void set_text(const char* utf8);
```

Set a new text and redraw, the cursor goes to its end. The text is copied and cut to `max_len` at a char boundary,
`nullptr` clears it.

### get_text / get_length

```cpp
const char* get_text() const;
std::size_t get_length() const;
```

Returns the zero terminated UTF-8 text and its length in bytes.

### clear

```cpp
void clear();
```

Clear the text.

### set_cursor / get_cursor

```cpp
void set_cursor(std::size_t pos);
std::size_t get_cursor() const;
```

Set or get the cursor position in chars (not bytes): 0 is before the first char, a position after the end is the end.
Only the old and the new cursor column are drawn, unless the text scrolls.

### cursor_at

```cpp
std::size_t cursor_at(vertex_type vertex);
```

Returns the cursor position closest to a point, e.g. to place the cursor with a tap. Only `x` is used.

### show_cursor / is_cursor_shown

```cpp
void show_cursor(bool visible);
bool is_cursor_shown() const;
```

Show or hide the cursor, e.g. to show which field is edited or to let the cursor blink. It is visible after
construction.

### place

```cpp
void place(const rect_type& rect);
```

Give the field a new rect, e.g. the box of a [layout](/vic/reference/layout/#widgets) part: `rect` is set, the text
is scrolled anew, so the cursor is visible in it. Nothing is drawn, `init()` draws the widget there.

| Parameter | Description |
|---|---|
| `rect` | The new rect of the widget |

### redraw

```cpp
void redraw();
```

Redraw the control: border, background, text and cursor.

## Delta drawing

`insert()`, `erase()`, `set_cursor()` and `show_cursor()` don't redraw the field. They repaint a strip of columns
around the change (an insert or erase from the change to the right edge): the background, every char which reaches
into the strip and the cursor, clipped to the strip with a `shader::clipping`. Chars of anti aliased fonts reach up to
a few pixels into their neighbors, the strip covers that with a margin of a quarter of the font height, so the result
is the same as a full redraw. Only when the text scrolls the whole text area is repainted.

## Events

The hit area is `rect`. The edit field has no own reaction to events, the event handler is called. An
[editor](/vic/reference/widgets/editor/) is the handler of its field and places the cursor at a tap. See
[input routing](/vic/reference/widgets/#input-routing).
