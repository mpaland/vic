---
title: groupbox
description: A rectangular or rounded frame with a title cut into the top border.
sidebar:
  order: 9
---

`groupbox` is a (rounded) frame with a title cut into the top border. It is static, draw it before the widgets inside
it.

## Header

```cpp
#include "widget/groupbox.h"
```

## Example

![groupbox example](/vic/widgets/groupbox.png)

```cpp
#include "widget/groupbox.h"
#include "widget/progress.h"
#include "font/Montserrat_10_aa2.h"

static vic::font::Montserrat_10_aa2 font;

vic::widget::groupbox::config_type cfg = { { 2, 2, 130, 44 }, 4U, &font, "FUEL",
                                           vic::color::gray, vic::color::white, vic::color::black };
vic::widget::groupbox grp(_head, cfg);
grp.init();   // first, then the widgets inside

vic::widget::progress::config_type bar_cfg = { { 12, 22 }, 108U, 12U, vic::widget::progress::left_to_right,
                                               0, 100, vic::color::green, vic::color::gray04, vic::color::none };
vic::widget::progress level(_head, bar_cfg);
level.init();
level.set_pos(70);
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Frame rect (right/bottom exclusive) |
| `radius` | `std::uint8_t` | Corner radius, 0 for sharp corners |
| `font` | `const font::font_type*` | Title font, must stay valid during the lifetime of the widget |
| `title` | `const char*` | Title text (UTF-8), `nullptr` for no title, must stay valid |
| `color_border` | `color::value_type` | Frame color |
| `color_title` | `color::value_type` | Title text color |
| `color_bg` | `color::value_type` | Background color of the frame interior, `color::none` leaves it untouched |

The title starts `radius + 4` pixel right of the left edge and is vertically centered on the top border line. Its area
is cleared with `color_bg`, so it cuts the border. With `color::none` the background and the border under the title
stay untouched.

A title which reaches over the right edge of the frame is cut and ends with three dots. A title which fits is drawn as
it is.

| Define | Default | Meaning |
|---|---|---|
| `VIC_WIDGET_GROUPBOX_MAX_LEN` | `31U` | Maximum length in bytes of a title which is cut. Can be defined before the include |

## Member functions

### Constructor

```cpp
groupbox(drv& head, const config_type& config);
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

### set_title

```cpp
void set_title(const char* title);
```

Set a new title and redraw.

| Parameter | Description |
|---|---|
| `title` | New title, `nullptr` for none, must stay valid |

### place

```cpp
void place(const rect_type& rect);
```

Give the group box a new place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part: frame and title are
inside the rect. With a font the frame starts half the font height below the top of the rect, which is the room of
the title, without a font the frame takes the complete rect. `radius` is limited to half of the smaller side of the
frame. Nothing is drawn, `init()` draws the widget there.

| Parameter | Description |
|---|---|
| `rect` | The new place of the widget: frame and title |

### redraw

```cpp
void redraw();
```

Redraw the control. With `color_bg` set this clears the interior, so the widgets inside have to be redrawn as well.

## Events

The hit area is `rect`. `groupbox` has no own event reaction. Widgets inside the group box are created after it, so
they receive the events at their position, the group box receives the events on its free area. See
[input routing](/vic/reference/widgets/#input-routing).
