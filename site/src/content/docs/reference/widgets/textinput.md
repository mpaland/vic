---
title: textinput
description: A modal text input with a caption, an edit field and an on-screen keyboard, accepted with enter, cancelled with cancel.
sidebar:
  order: 19.5
---

`textinput` asks for a line of text: a modal box with a caption bar, an [edit field](/vic/reference/widgets/editfield/)
and an [on-screen keyboard](/vic/reference/widgets/keyboard/), drawn over the screen. Enter accepts the text, cancel
brings back the text the box was shown with. It keeps no copy of the screen below it: closing it calls the `on_close`
callback, and the application redraws its screen there. One object serves all inputs, nothing is allocated.

The box holds an `editfield`, a `keyboard` and an [`editor`](/vic/reference/widgets/editor/), so typing works
exactly like with these three widgets: char keys insert at the cursor, backspace erases, a long tap on backspace
clears the text, the cursor keys and a tap on the field move the cursor.

## Header

```cpp
#include "widget/textinput.h"
```

## Example

```cpp
#include "widget/textinput.h"
#include "font/Montserrat_12_aa2.h"
#include "font/Montserrat_16_aa4.h"

static vic::font::Montserrat_12_aa2 font;
static vic::font::Montserrat_16_aa4 font_caption;
typedef vic::widget::textinput textinput_type;

void redraw_screen()
{
  // clear the screen and init() the widgets below the box
}

void on_close(textinput_type& box, bool accepted, void* arg)
{
  (void)arg;
  redraw_screen();                      // the box keeps no background
  if (accepted) {
    // search for box.get_text()
  }
}

textinput_type::config_type cfg = { { 0, 0, 0, 0 }, 3U, 4U, 3U, 40U, 0U,                    // the whole screen, radius, padding, gap, max_len, mask
                                    &font, &font_caption, nullptr, 0U,                      // fonts, layouts: QWERTY and symbols
                                    vic::color::white, vic::color::gray02, vic::color::none, // color_text, color_bg, color_border
                                    vic::color::white, vic::color::darkblue,                // color_caption, color_caption_bg
                                    vic::color::black, vic::color::cyan,                    // color_field, color_cursor
                                    vic::color::gray04, vic::color::gray08,                 // color_key, color_key_special
                                    vic::color::gray10, vic::color::black };                // color_key_pressed, color_text_pressed
textinput_type input(_head, cfg);       // create it after the other widgets of the screen
input.set_on_close(on_close, nullptr);
input.show("Search station", "80s");
```

A PIN with the numeric pad, the digits shown as dots:

```cpp
static const vic::widget::keyboard::layout_type* const pin_layouts[] = { &vic::widget::keyboard::layout_numeric() };
cfg.layouts      = pin_layouts;
cfg.layout_count = 1U;
cfg.max_len      = 6U;
cfg.mask         = vic::widget::editfield::MASK_DOT;
```

The numeric pad has no cancel key: such a box closes by enter, a long enter or `close()`.

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Box rect, an empty rect (`{ 0, 0, 0, 0 }`) for the whole screen |
| `radius` | `std::uint8_t` | Corner radius of the box and the keys, 0 for sharp corners |
| `padding` | `std::uint8_t` | Inner spacing in pixel |
| `gap` | `std::uint8_t` | Gap between the keys |
| `max_len` | `std::uint8_t` | Maximum text length in bytes, 0 for `VIC_WIDGET_EDITFIELD_LEN` (63) |
| `mask` | `std::uint16_t` | Mask char of the field, `MASK_DOT` for drawn dots, 0 to show the text (see [editfield](/vic/reference/widgets/editfield/)) |
| `font` | `const font::font_type*` | Field and key font, must stay valid |
| `font_caption` | `const font::font_type*` | Caption font, `nullptr` for `font`, must stay valid |
| `layouts` | `const keyboard::layout_type* const*` | Keyboard layouts, `nullptr` for `layout_qwerty()` and `layout_symbols()`, must stay valid |
| `layout_count` | `std::uint8_t` | Number of layouts |
| `color_text` | `color::value_type` | Text color of the field and the keys |
| `color_bg` | `color::value_type` | Box color, also between the keys |
| `color_border` | `color::value_type` | Border of the box, the field and the keys, `color::none` for none |
| `color_caption` | `color::value_type` | Caption color |
| `color_caption_bg` | `color::value_type` | Caption bar color |
| `color_field` | `color::value_type` | Field background |
| `color_cursor` | `color::value_type` | Cursor color |
| `color_key` | `color::value_type` | Char key color |
| `color_key_special` | `color::value_type` | Special key color (backspace, enter, shift, switch, cancel) |
| `color_key_pressed` | `color::value_type` | Key color while pressed or focused |
| `color_text_pressed` | `color::value_type` | Key caption color while pressed or focused |

Layout, from top to bottom:

- The caption bar: one line of `font_caption` and the padding. It is always there, `show()` with no caption leaves
  it empty.
- The edit field: one line of `font` and twice the padding, a text wider than the field scrolls.
- The keyboard: the rest of the box. All keys of a layout have the same unit width, the widest row fills the width.

The rects of the field and the keyboard are set when the object is created and by `place()`. On a 320 x 240 screen
with a 12 pixel font the field is about 20 pixels high and each of the four keyboard rows about 45 pixels.

To close by touch, a layout needs the cancel key `'\x1B'` and enter `'\r'`. The predefined letter layouts have both.

## Member functions

### Constructor

```cpp
textinput(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration params |

Create the box after the other widgets of the screen. While it is open it covers the whole screen for the event
routing, and the widget created last receives an event.

### show

```cpp
void show(const char* caption, const char* text = nullptr);
```

Draw the box over the screen with `text` in the field and the cursor at its end. The keyboard shows its first layout
without shift.

| Parameter | Description |
|---|---|
| `caption` | Caption (UTF-8), `nullptr` for an empty caption bar, must stay valid while the box is open |
| `text` | Text (UTF-8) in the field at the start, copied and cut to `max_len`, `nullptr` for an empty field |

A `show()` on an open box first closes it, not accepted.

```cpp
void show(bool on = true);
```

Show or hide the widget with its field and keyboard, like `show()` of every widget. It does not open or close the
box: a hidden box draws nothing and gets no event, after `show(true)` `init()` draws the box if it is open.

### place

```cpp
void place(const rect_type& rect);
```

Give the box its place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part. It sets the box rect, cut at
the screen, and the rects of the field and the keyboard in it, like at the construction. Padding, gap, corner radius
and the fonts stay: a caption which is wider than the box is cut at its edge, a box which is too low loses the
keyboard first, then the field. Unlike in the configuration, an empty rect gives an empty box. Nothing is drawn,
`init()` draws an open box there. An open box still takes the events of the whole screen.

| Parameter | Description |
|---|---|
| `rect` | The new place of the box |

### close

```cpp
void close(bool accept = false);
```

Close the box like enter (`accept` true) or like cancel: the text of `show()` is back. The focus goes back to the
widget which had it at `show()`, then the `on_close` callback is called. The box is not erased, the callback redraws
the screen. A closed box is not closed again. Use it for a timeout or a page change.

### set_on_close

```cpp
void set_on_close(on_close_type handler, void* arg = nullptr);

typedef void (*on_close_type)(textinput& box, bool accepted, void* arg);
```

Set the close callback, `nullptr` for none. It is called after the box is closed (`is_open()` is false):
`accepted` is true for enter and false for cancel, a long enter, `close()` and a replaced box. `get_text()` returns
the text. Redraw the screen in the callback: clear it and call `init()` on the widgets below the box. The callback
may `show()` the next input.

### get_text / is_open / is_accepted

```cpp
const char* get_text() const;
bool is_open() const;
bool is_accepted() const;
```

`get_text()` returns the text of the field (UTF-8), also after the box is closed, until the next `show()`.
`is_open()` is true while the box is shown, `is_accepted()` returns the result of the last close (false while the box
is open).

### show_cursor

```cpp
void show_cursor(bool on);
```

Hide or show the cursor of the field. The cursor does not blink by itself: call it from a timer to let it blink.

### get_field_rect / get_keyboard_rect

```cpp
rect_type get_field_rect() const;
rect_type get_keyboard_rect() const;
```

Return the rects of the field and the keyboard, for example for the cursor of a touch demo.

### redraw / init

```cpp
void redraw();
virtual void init() final;
```

Draw the whole box if it is open, a closed box draws nothing. Call it after a widget below the box was updated while
the box was open, because such an update draws over the box. Better, pause those updates while `is_open()` is true.

## Events

While the box is open, `is_inside()` is true for the whole screen, so `base::event()` gives every touch to the box:

- Touches on the keyboard and the field go to them: keys are pressed, released and entered, a tap on the field
  places the cursor.
- Enter closes the box, accepted. Cancel and a long tap on enter close it, not accepted.
- Taps on the caption, beside the keys or outside the box are ignored. They don't reach the widgets below.

A closed box is transparent for events.

## Focus

If a widget has the focus at `show()` (an application operated by buttons), the keyboard takes it, and `close()`
gives it back. While the box is open the focus stays in it:

- NEXT / PREV move to the next / previous key and wrap around at the last / first key.
- ENTER enters the focused key. On enter the box closes, accepted, on cancel or a long ENTER on enter it closes, not
  accepted.

A touch application has no focused widget, so the box takes none and no key is drawn focused. The widget which had
the focus at `show()` must stay alive until the box is closed.
