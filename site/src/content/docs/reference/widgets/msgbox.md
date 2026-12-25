---
title: msgbox
description: A modal message box with an icon, a caption, a wrapped text and buttons, centered on the screen and sized by its content.
sidebar:
  order: 12.8
---

`msgbox` is a modal message box: an icon, a caption bar, a word wrapped text and up to four buttons, drawn over the
screen and centered on it. The box takes its size from the content. It keeps no copy of the screen below it, so
closing it calls the `on_close` callback with the result (the index of the button), and the application redraws its
screen there. One box object serves all messages: nothing is allocated, and closing never deletes it.

Compared with other libraries:

- The buttons are one string, `"Yes\nNo\nCancel"`. A literal is static, so nothing can dangle, and there is no
  end marker and no count to get wrong.
- The result is the button index, so the application never compares button texts.
- `close()` covers timeouts and boxes without buttons.
- The box never blocks: it lives in the main loop like every other widget.

## Header

```cpp
#include "widget/msgbox.h"
```

## Example

![msgbox example](/vic/widgets/msgbox.png)

```cpp
#include "widget/msgbox.h"
#include "font/Montserrat_12_aa2.h"
#include "font/Montserrat_16_aa4.h"

static vic::font::Montserrat_12_aa2 font;
static vic::font::Montserrat_16_aa4 font_caption;
typedef vic::widget::msgbox msgbox_type;

void redraw_screen()
{
  // clear the screen and init() the widgets below the box
}

void on_close(msgbox_type& box, std::uint8_t result, void* arg)
{
  (void)box; (void)arg;
  redraw_screen();                      // the box keeps no background
  if (result == 0U) {
    // "Yes": delete the log file
  }
}

msgbox_type::config_type cfg = { 260U, 4U, 6U, &font, &font_caption,                       // max_width, radius, padding, fonts
                                 vic::color::white, vic::color::gray02, vic::color::gray08, // color_text, color_bg, color_border
                                 vic::color::white, vic::color::darkblue,                   // color_caption, color_caption_bg
                                 vic::color::gray04, vic::color::gray08,                    // color_button, color_button_pressed
                                 vic::color::none };                                        // color_icon: standard colors
msgbox_type box(_head, cfg);            // create it after the other widgets of the screen
box.anti_aliasing_enable();
box.set_on_close(on_close, nullptr);
box.show("Delete", "Delete the log file of job 41?", msgbox_type::ICON_QUESTION, "Yes\nNo\nCancel", 1U);
```

More messages through the same box:

```cpp
box.show("Info", "Job 42 is printing.", msgbox_type::ICON_INFO);                  // one "OK" button
box.show("Battery low", "Connect the charger.", msgbox_type::ICON_WARNING, "OK\nLater");
box.show("Update", "Firmware 2.1 is installed.", xpm_update);                     // a custom XPM3 icon
box.show(nullptr, "Cleaning, please wait ...", msgbox_type::ICON_NONE, nullptr);  // no buttons ...
box.close();                                                                      // ... closed by the application
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `max_width` | `std::uint16_t` | Maximum box width, 0 for the screen width |
| `radius` | `std::uint8_t` | Corner radius of the box and the buttons, 0 for sharp corners |
| `padding` | `std::uint8_t` | Inner spacing in pixel |
| `font` | `const font::font_type*` | Text and button font, must stay valid |
| `font_caption` | `const font::font_type*` | Caption font, `nullptr` for `font`, must stay valid |
| `color_text` | `color::value_type` | Text and button caption color |
| `color_bg` | `color::value_type` | Box color, also the glyph color of the built-in icons |
| `color_border` | `color::value_type` | Border color of the box and the buttons, `color::none` for no border |
| `color_caption` | `color::value_type` | Caption color |
| `color_caption_bg` | `color::value_type` | Caption bar color |
| `color_button` | `color::value_type` | Button color |
| `color_button_pressed` | `color::value_type` | Button color while pressed |
| `color_icon` | `color::value_type` | Color of the built-in icons, `color::none` for the standard colors (blue, amber, red, blue) |

Layout:

- The box is as wide as its widest part: the caption, the icon with the text, or the button row. It is never wider
  than `max_width`, and the text is wrapped to fit.
- The height is the caption bar, the body (the icon and the text side by side, at least as high as the icon) and the
  button row.
- The text wraps at spaces and `'\n'` forces a line break. A line is at most `VIC_WIDGET_MSGBOX_LINE_LEN` (63)
  bytes. A word wider than the box is not broken. Lines that don't fit on the screen are not drawn.
- The caption is one line.
- All buttons have the same width: the widest caption plus one line height on both sides. The row is centered.
- The built-in icons are two text lines high and drawn with primitives, so they scale with the font and need no
  assets. The glyph (i, !, x, ?) is cut out in `color_bg`, with a 1 pixel stroke below 20 pixels.

On a monochrome display, a white caption bar with black text and white icons work well. The selected button is
inverted, and `color_button_pressed` black shows the press:

```cpp
const msgbox_type::config_type oled = { 0U, 2U, 2U, &font_6x8, nullptr,
                                        ON, OFF, ON, OFF, ON, OFF, OFF, ON };
```

## Member functions

### Constructor

```cpp
msgbox(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration params |

Create the box after the other widgets of the screen. While it is open it covers the whole screen for the event
routing, and the widget created last receives an event.

### show

```cpp
void show(const char* caption, const char* text, std::uint8_t icon = ICON_NONE,
          const char* buttons = "OK", std::uint8_t default_button = 0U);
void show(const char* caption, const char* text, const char** xpm,
          const char* buttons = "OK", std::uint8_t default_button = 0U);
```

Show a message: lay out the box, take the focus, and draw the box over the screen.

| Parameter | Description |
|---|---|
| `caption` | Caption (UTF-8), `nullptr` for no caption bar |
| `text` | Text (UTF-8), wrapped, `'\n'` breaks a line, `nullptr` for none |
| `icon` | `ICON_NONE`, `ICON_INFO`, `ICON_WARNING`, `ICON_ERROR` or `ICON_QUESTION` |
| `xpm` | A custom icon in XPM3 format, `nullptr` for none |
| `buttons` | The button captions separated by `'\n'`, up to `VIC_WIDGET_MSGBOX_BUTTONS` (4), `nullptr` for none |
| `default_button` | Index of the selected button, 0 if it is out of range |

Caption, text, buttons and XPM are not copied, they must stay valid while the box is open. A `show()` on an open box
first closes it with `RESULT_NONE`. Pass `ICON_NONE` for no icon: a plain 0 is ambiguous between the two overloads.

```cpp
void show(bool on = true);
```

Show or hide the widget, like `show()` of every widget. It does not open or close the box: a hidden box draws
nothing and gets no event, after `show(true)` `init()` draws the box if it is open. The box has no `place()`, it
arranges itself on the screen.

### close

```cpp
void close(std::uint8_t result = RESULT_NONE);
```

Close the box: the focus goes back to the widget which had it at `show()`, then the `on_close` callback gets
`result`. The box is not erased, the callback redraws the screen. A closed box is not closed again. Use it for a box
without buttons, a timeout or a page change.

### set_on_close

```cpp
void set_on_close(on_close_type handler, void* arg = nullptr);

typedef void (*on_close_type)(msgbox& box, std::uint8_t result, void* arg);
```

Set the close callback, `nullptr` for none. It is called after the box is closed (`is_open()` is false) with the
index of the button (0 is the first one), or `RESULT_NONE` for `close()` and a replaced box. Redraw the screen
in the callback: clear it and call `init()` on the widgets below the box. The callback may `show()` the next message.

### is_open / get_result / get_selected

```cpp
bool is_open() const;
std::uint8_t get_result() const;
std::uint8_t get_selected() const;
```

`is_open()` is true while the box is shown. `get_result()` returns the result of the last close (`RESULT_NONE` while
the box is open), and `get_selected()` the index of the selected button.

### get_button_rect

```cpp
rect_type get_button_rect(std::uint8_t i) const;
```

Returns the rect of button `i` of the box shown last, for example for the cursor of a touch demo.

### anti_aliasing_enable

```cpp
void anti_aliasing_enable(bool enable = true);
```

Smooth the built-in icons and the rounded corners. An open box is redrawn.

### redraw / init

```cpp
void redraw();
virtual void init() final;
```

Draw the whole box if it is open, a closed box draws nothing. Call it after a widget below the box was updated while
the box was open, because such an update draws over the box. Better, pause those updates while `is_open()` is true.

## Events

While the box is open, `is_inside()` is true for the whole screen, so `base::event()` gives every touch to the box:

- `event_down` on a button shows it pressed, and `event_up` releases it.
- `event_tap` or `event_long_tap` on a button closes the box with the index of that button.
- Taps beside the buttons, also outside the box, are ignored. They don't reach the widgets below.

A closed box is transparent for events.

## Focus

`show()` takes the focus and `close()` gives it back. While the box is open it keeps the focus:

- NEXT / PREV select the next / previous button, wrapping around.
- ENTER presses the selected button and closes the box with its index. A long ENTER does the same.
- A box without buttons takes all events and stays open until `close()`.

The selected button is drawn inverted (`color_text` with the caption in `color_button`). Pressing, releasing and
selecting draw only the affected buttons. The widget which had the focus at `show()` must stay alive until the box
is closed.
