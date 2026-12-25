---
title: keyboard
description: An on-screen keyboard with backspace, enter, cancel, cursor keys, shift and switchable layouts (numeric, decimal, hex, QWERTY, QWERTZ, symbols).
sidebar:
  order: 10.5
---

`keyboard` is an on-screen keyboard for touch displays. It is one widget for all keys: it resolves the key under the
event position, shows it pressed and reports the entered key to its event handler. It is just a keyboard: an
[editor](/vic/reference/widgets/editor/) connects it to an [editfield](/vic/reference/widgets/editfield/). It has
backspace, enter, cancel, cursor keys, a shift key with caps lock and a switch key which cycles through the layouts of
the config.
Numeric, decimal, hex, QWERTY, QWERTZ and symbol layouts are predefined, own layouts are a few strings. Without a touch
it is operated by buttons, key by key with the [focus](/vic/reference/widgets/#focus-and-buttons), and it works on
monochrome displays.

## Header

```cpp
#include "widget/keyboard.h"
```

## Example

![keyboard example](/vic/widgets/keyboard.png)

```cpp
#include "widget/keyboard.h"
#include "font/Montserrat_12_aa2.h"

static vic::font::Montserrat_12_aa2 font;
typedef vic::widget::keyboard kb_type;

// German keyboard, the switch key toggles to the digits and symbols
static const kb_type::layout_type* layouts[] = { &kb_type::layout_qwertz(), &kb_type::layout_symbols() };
kb_type::config_type cfg = { { 112, 96, 314, 194 }, 3U, 3U, &font, layouts, 2U,
                             vic::color::white, vic::color::white, vic::color::gray04, vic::color::gray02,
                             vic::color::gray08, vic::color::black, vic::color::none };
kb_type kb(_head, cfg);

// the application takes the keys itself
void on_key(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)v; (void)arg;
  if ((ev == vic::widget::event_tap) && (static_cast<kb_type&>(w).get_key() == kb_type::KEY_ENTER)) {
    // enter
  }
}

kb.init();
kb.set_event_handler(on_key, nullptr);
```

Or the editor types the keys into an edit field, see [editor](/vic/reference/widgets/editor/):

```cpp
vic::widget::editor::config_type ed_cfg = { &kb, &name };     // name is a widget::editfield
vic::widget::editor ed(_head, ed_cfg);
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Keyboard rect (right/bottom exclusive) |
| `radius` | `std::uint8_t` | Corner radius of the keys, 0 for sharp corners |
| `gap` | `std::uint8_t` | Gap between the keys |
| `font` | `const font::font_type*` | Key font, must stay valid |
| `layouts` | `const layout_type* const*` | Layouts, the switch key cycles through them, must stay valid |
| `layout_count` | `std::uint8_t` | Number of layouts |
| `color_text` | `color::value_type` | Caption and symbol color |
| `color_text_pressed` | `color::value_type` | Caption and symbol color of a pressed or focused key |
| `color_key` | `color::value_type` | Char key color |
| `color_key_special` | `color::value_type` | Color of the special keys (backspace, enter, cancel, cursor, shift, switch) |
| `color_key_pressed` | `color::value_type` | Key color while pressed |
| `color_bg` | `color::value_type` | Background between the keys, `color::none` to leave it untouched |
| `color_border` | `color::value_type` | Key border color, `color::none` for no border |

The symbols of backspace, enter, cancel (✕), the cursor keys (◀ ▶) and shift are drawn with primitives, so the font
needs no arrow glyphs. For the
German layout the font needs the Latin-1 chars (all fonts of VIC have them).

### Monochrome displays

A 1 bit display switches every non-black color on, so gray keys with white captions would be white blocks. Use black
keys with white borders and captions, and an inverted pressed key:

```cpp
kb_type::config_type cfg = { { 0, 14, 64, 64 }, 0U, 1U, &font_6x8, layouts, 1U,
                             vic::color::white,  vic::color::black,     // color_text, color_text_pressed
                             vic::color::black,  vic::color::black,     // color_key, color_key_special
                             vic::color::white,  vic::color::black,     // color_key_pressed, color_bg
                             vic::color::white };                       // color_border
```

Use a font without anti aliasing (`LCD_6x8`, `LCD_6x10`): anti aliased edge pixels blend to a non-black color and
switch on, which makes the glyphs bold and blurs small captions.

## Layouts

```cpp
typedef struct tag_layout_type {
  const char*         name;         // caption of the switch key which leads to this layout, e.g. "abc" or "123"
  const char* const*  rows;         // one UTF-8 string per row, one key per char
  std::uint8_t        row_count;    // number of rows
} layout_type;
```

- A row is a UTF-8 string with one key per char.
- The special keys are control chars: `'\b'` backspace, `'\r'` enter, `'\x0E'` shift, `'\x0F'` layout switch,
  `'\x11'` cursor left, `'\x12'` cursor right and `'\x1B'` cancel.
- Adjacent equal special keys or spaces form one wider key: `"\x0F\x0F\x1B\x11  \x12.\r\r"` is a switch key of two
  units, cancel, cursor left, a space key of two units, cursor right, a `.` key and an enter key of two units.
- `'\x1F'` behind a key widens the key by half a unit, `'\x1E'` is a gap of half a unit.
  `"\x0E\x1Fzxcvbnm\b\x1F"` is a shift key and a backspace key of one and a half units, `"\x0E\x1F\x1Eyx"` a shift
  key of one and a half units, a gap of half a unit and the keys `y` and `x`.
- All keys of a layout have the same unit width. The widest row fills the rect, shorter rows are centered, which
  gives the half key offset of the middle row of a QWERTY keyboard.
- The rows share the height of the rect.

| Function | Name | Rows |
|---|---|---|
| `layout_numeric()` | `123` | `123` `456` `789` and backspace, `0`, enter |
| `layout_decimal()` | `123` | digits, `-`, `.`, backspace and a wide enter |
| `layout_hex()` | `hex` | `0` to `9`, `A` to `F`, backspace and enter |
| `layout_qwerty()` | `abc` | English letters, shift and backspace of 1.5 units, and the bottom row switch, ✕, ◀, space, ▶, `.`, enter |
| `layout_qwertz()` | `abc` | German letters with `ü` `ö` `ä` `ß`, shift of 1.5 units and a gap of half a unit (`y` below `d`), backspace, and the same bottom row |
| `layout_symbols()` | `123` | digits and punctuation, backspace, and the same bottom row |

The numeric, decimal and hex pads have no cancel and cursor keys, an [editor](/vic/reference/widgets/editor/) cancels
them with a long enter.

An own layout is an array of strings and a `layout_type`, e.g. a phone dial pad:

```cpp
static const char* const dial_rows[] = { "123", "456", "789", "*0#", "\b\b\r" };
static const kb_type::layout_type dial = { "dial", dial_rows, 5U };
```

## Member functions

### Constructor

```cpp
keyboard(drv& head, const config_type& config);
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

### get_key

```cpp
std::uint16_t get_key() const;
```

Returns the last entered key: the char (in upper case if shifted), `KEY_BACKSPACE`, `KEY_ENTER`, `KEY_CANCEL`,
`KEY_LEFT`, `KEY_RIGHT`, `KEY_SHIFT`, `KEY_SWITCH`, or `KEY_NONE` if no key was entered yet. Read it in the event
handler.

### set_layout / get_layout

```cpp
void set_layout(std::uint8_t index);
std::uint8_t get_layout() const;
```

Select a layout of `config.layouts` and redraw, shift is released. A focused key stays at its row and position if
the new layout has a key there, else the focus goes to the first key.

### set_shift / get_shift

```cpp
void set_shift(bool shift, bool lock = false);
bool get_shift() const;
```

Set the shift state: `shift` for a one-shot shift, with `lock` for caps lock. Only the keys whose caption changes
and the shift key are drawn.

### keep_focus

```cpp
void keep_focus(bool keep = true);
```

Keep the focus on the keyboard: NEXT / PREV wrap around at the last / first key, and enter and cancel don't pass
the focus on. The owner of the keyboard ends the entry, as the modal [textinput](/vic/reference/widgets/textinput/)
does.

### place

```cpp
void place(const rect_type& rect);
```

Give the keyboard a new rect, e.g. the box of a [layout](/vic/reference/layout/#widgets) part: `rect` is set, the
keys share it. `gap`, `radius` and the font stay: a caption which reaches over the edge of the keyboard is
cut there, a key below 5 pixel shows no symbol. Nothing is drawn, `init()` draws the keyboard there.

| Parameter | Description |
|---|---|
| `rect` | The new rect of the keyboard |

### redraw

```cpp
void redraw();
```

Redraw the keyboard: background and all keys.

## Events

The hit area is `rect`, every position in the cell of a key (including the gaps) belongs to that key.

| Event | Reaction |
|---|---|
| `event_down` | The key is drawn pressed |
| `event_up` | The pressed key is released |
| `event_tap` | The key is entered: `get_key()` returns it (a char in upper case while shift is on, a one-shot shift is released), shift toggles shift, switch selects the next layout |
| `event_long_tap` | Like a tap, but shift toggles caps lock (an editor clears the text on a long backspace and cancels on a long enter) |

Upper case covers `a` to `z` and the Latin-1 letters `à` to `þ` (`ß` stays). The event handler is called after the
key was entered. See [input routing](/vic/reference/widgets/#input-routing).

## Focus

With `base::focus()` the keyboard is operated by buttons (see
[focus and buttons](/vic/reference/widgets/#focus-and-buttons)). It takes the focus at its first key (coming with
`event_prev` at its last key), the focused key is drawn like a pressed key. `event_next` / `event_prev` move to the
next / previous key, row by row, past the last / first key the focus moves to the next widget. ENTER
(`event_down`, `event_up`, `event_tap`, `event_long_tap`) acts on the focused key like a touch. The focus stays, except
on enter and cancel: they end the entry, so the focus moves to the next widget. With `keep_focus()` the focus stays
in the keyboard: NEXT / PREV wrap around, and enter and cancel keep it.
