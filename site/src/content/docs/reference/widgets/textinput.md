---
title: textinput
description: A single line edit field with a cursor, typed into by an on-screen keyboard or a key driver, with a mask for PINs.
sidebar:
  order: 19.5
---

`textinput` is a single line edit field. The text is edited at its end: `key()` appends a char, `'\b'` deletes the
last one. The keys come from the on-screen [keyboard](/vic/reference/widgets/keyboard/) or from any key driver of the
application. A mask char shows a PIN or a password as `****`. A text wider than the field scrolls left, so its end and
the cursor stay visible.

![Keyboard demo](/vic/media/demo_keyboard.png)

## Header

```cpp
#include "widget/textinput.h"
```

## Example

```cpp
#include "widget/textinput.h"
#include "font/Montserrat_16_aa4.h"

static vic::font::Montserrat_16_aa4 font;

// a PIN field, at most 6 digits, shown as '*'
vic::widget::textinput::config_type cfg = { { 10, 22, 96, 46 }, &font, 6U, '*',
                                            vic::color::white, vic::color::black, vic::color::cyan, vic::color::gray08 };
vic::widget::textinput pin(_head, cfg);
pin.init();
pin.key('4');
pin.key('7');
pin.key('\b');          // "4"
pin.get_text();         // "4"
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Widget rect (right/bottom exclusive) |
| `font` | `const font::font_type*` | Font, must stay valid |
| `max_len` | `std::uint8_t` | Maximum text length in bytes (UTF-8), 0 or more than `VIC_WIDGET_TEXTINPUT_LEN` for `VIC_WIDGET_TEXTINPUT_LEN` |
| `mask` | `std::uint16_t` | Char shown instead of every char of the text, e.g. `'*'`, 0 to show the text |
| `color_text` | `color::value_type` | Text color |
| `color_bg` | `color::value_type` | Background color, must not be `color::none` |
| `color_cursor` | `color::value_type` | Cursor color |
| `color_border` | `color::value_type` | Border color, `color::none` for no border |

The text is copied into the widget. `VIC_WIDGET_TEXTINPUT_LEN` (default 63) is the size of that buffer in bytes, define
it before the include to change it. The text is vertically centered with two pixels of padding left and right, the
cursor is a one pixel bar behind the last char.

## Member functions

### Constructor

```cpp
textinput(drv& head, const config_type& config);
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

### key

```cpp
bool key(std::uint16_t code);
```

Process a key: a printable char is appended, `'\b'` deletes the last char. Other control codes (e.g. `'\r'` for enter)
are not handled and left to the application. Returns true if the text changed, false if the key is not handled, the
text is full (`max_len`, a char of two or three UTF-8 bytes needs room for all of them) or empty (backspace).

| Parameter | Description |
|---|---|
| `code` | Char in 16 bit UNICODE format |

### backspace

```cpp
bool backspace();
```

Delete the last char (all bytes of it). Returns false if the text is empty.

### set_text

```cpp
void set_text(const char* utf8);
```

Set a new text and redraw. The text is copied and cut to `max_len` at a char boundary, `nullptr` clears it.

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
void set_cursor(bool visible);
bool get_cursor() const;
```

Show or hide the cursor, e.g. to show which field has the focus or to let the cursor blink. It is visible after
construction.

### redraw

```cpp
void redraw();
```

Redraw the control: border, background, text and cursor.

## Delta drawing

`key()`, `backspace()` and `set_cursor()` don't redraw the field. They repaint a strip of columns around the change:
the background, every char which reaches into the strip and the cursor, clipped to the strip with a
`shader::clipping`. Chars of anti aliased fonts reach up to a few pixels into their neighbors, the strip covers that
with a margin of a quarter of the font height, so the result is the same as a full redraw. Only when the text scrolls
the whole text area is repainted.

## Events

The hit area is `rect`. The text input has no own reaction to events, the event handler is called, e.g. to give the
field the focus by setting it as the target of a keyboard. See [input routing](/vic/reference/widgets/#input-routing).
