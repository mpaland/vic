---
title: button
description: A push button with a centered caption, an optional XPM icon, a pressed and a latched look.
sidebar:
  order: 5
---

`button` is a push button with a centered caption and an optional XPM icon above it, also a soft key or icon label. It
shows the pressed look between `event_down` and `event_up`, the tap itself is reported to the event handler. In
addition it has an active (latched) look, for example for the selected page of a soft key bar. Without an icon it is a
plain push button.

## Header

```cpp
#include "widget/button.h"
```

## Example

![button example](/vic/widgets/button.png)

```cpp
#include "widget/button.h"
#include "font/LCD_6x10.h"

static vic::font::LCD_6x10 font;

void on_ok(vic::widget::base& w, vic::vertex_type pos, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)pos; (void)arg;
  if (ev == vic::widget::event_tap) {
    // OK tapped
  }
}

vic::widget::button::config_type cfg = { { 10, 10, 70, 30 }, 4U, &font, "OK",
                                         vic::color::white, vic::color::gray04, vic::color::gray08, vic::color::gray10,
                                         nullptr, vic::color::none };
vic::widget::button btn(_head, cfg);
btn.init();
btn.set_event_handler(on_ok);
```

### With an icon

![button with icon example](/vic/widgets/button_icon.png)

```cpp
// 12 x 10 icon
static const char* xpm_map[] = {
  "12 10 2 1", "  c None", ". c #40E0FF",
  "   ..       ", "  .  .      ", " .    .     ", ".      .    ", ".       .   ",
  " .       .  ", "  .       . ", "   .     .  ", "    .   .   ", "     ...    "
};

vic::widget::button::config_type cfg = { { 164, 170, 200, 196 }, 3U, &font, "MAP",
                                         vic::color::white, vic::color::gray04, vic::color::gray08, vic::color::gray08,
                                         xpm_map, vic::color::darkblue };
vic::widget::button sk(_head, cfg);
sk.init();
sk.set_active(true);   // selected / latched look
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Button rect (right/bottom exclusive) |
| `radius` | `std::uint8_t` | Corner radius, 0 for sharp corners |
| `font` | `const font::font_type*` | Caption font, must stay valid |
| `caption` | `const char*` | Caption (UTF-8), `nullptr` for a blank button, must stay valid |
| `color_text` | `color::value_type` | Caption color |
| `color_bg` | `color::value_type` | Button color |
| `color_bg_pressed` | `color::value_type` | Button color while pressed |
| `color_border` | `color::value_type` | Border color, `color::none` for no border |
| `xpm` | `const char**` | Icon in XPM3 format, `nullptr` for none, must stay valid |
| `color_bg_active` | `color::value_type` | Button color in active (latched) state, `color::none` if not used |

Icon and caption are stacked with a gap of 2 pixel and centered as a block in `rect`. Without an icon it is a plain
button, without a caption a plain icon. The icon is rendered by an internal [`image`](/vic/reference/widgets/image/),
which is excluded from the event routing. With `VICPIC_DISABLE_SUPPORT_XPM` the button has no icon and `xpm` is ignored.

A caption which is wider than the button is cut and ends with three dots, a caption which fits is drawn as it is. An
icon which is bigger than the button is not drawn.

| Define | Default | Meaning |
|---|---|---|
| `VIC_WIDGET_BUTTON_MAX_LEN` | `31U` | Maximum length in bytes of a caption which is cut, without the three dots. Can be defined before the include |

## Member functions

### Constructor

```cpp
button(drv& head, const config_type& config);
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

### set_caption

```cpp
void set_caption(const char* caption);
```

Set a new caption and redraw.

| Parameter | Description |
|---|---|
| `caption` | New caption, `nullptr` for none, must stay valid |

### set_active

```cpp
void set_active(bool active);
```

Set the active (latched) state, redrawn on change.

| Parameter | Description |
|---|---|
| `active` | True for the active look |

### is_active

```cpp
bool is_active() const;
```

Returns the active state.

### is_pressed

```cpp
bool is_pressed() const;
```

Returns the pressed state: true while the button is pressed (between `event_down` and `event_up`).

### place

```cpp
void place(const rect_type& rect);
```

Give the button a new rect, e.g. the box of a [layout](/vic/reference/layout/#widgets) part. The corner radius is
limited to half of the smaller side of the rect, the `radius` of the configuration is taken again in a bigger
rect. Nothing is drawn, `init()` draws the button there.

| Parameter | Description |
|---|---|
| `rect` | The new rect of the button |

### redraw

```cpp
void redraw();
```

Redraw the control. The background is `color_bg_pressed` while pressed, else `color_bg_active` if active, else
`color_bg`.

## Events

The hit area is `rect`.

| Event | Reaction |
|---|---|
| `event_down` | Pressed look (`color_bg_pressed`) |
| `event_up` | Released look (`color_bg`) |
| `event_tap`, `event_long_tap` | None, reported to the event handler |

The event handler is called for every event after the button reacted. See
[input routing](/vic/reference/widgets/#input-routing).

The active state is not changed by events. A soft key bar sets it in the event handler, so the tapped key becomes the
active one:

```cpp
vic::widget::button* softkeys[4];

void on_softkey(vic::widget::base& w, vic::vertex_type pos, vic::widget::event_type ev, void* arg)
{
  (void)pos; (void)arg;
  if (ev == vic::widget::event_tap) {
    for (std::size_t i = 0U; i < 4U; ++i) {
      softkeys[i]->set_active(softkeys[i] == &w);
    }
  }
}
```

See the [input example](/vic/examples/input/).

With the focus (`base::focus()`) a ring in `color_text` shows 2 pixel inside the rect, ENTER acts like a touch. See [focus and buttons](/vic/reference/widgets/#focus-and-buttons).
