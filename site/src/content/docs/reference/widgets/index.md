---
title: Widgets
description: The widget base class, the config_type pattern, redraw behaviour and the input event routing of the vic widgets.
sidebar:
  label: Overview
  order: 0
---

Widgets are ready made controls like gauges, labels, buttons and sliders. They live in `src/widget/`, one header per
widget, all in the namespace `vic::widget`. Every widget draws through its own drawing context (and text context) on
the head it was created for, so a widget works on every graphic head, on a `framebuffer` and on a `multihead`.

![Widget demo](/vic/media/demo_widget.gif)

## Concept

All widgets derive from `vic::widget::base` (`widget/widget.h`) and follow the same pattern:

1. Fill a `config_type` struct. It is a plain aggregate without defaults, every member is set in declaration order.
2. Construct the widget with the head and the config: `widget(drv& head, const config_type& config)`. The config is
   copied, pointers inside it (fonts, captions, bands, markers, colors, XPM images) must stay valid.
3. Call `init()` to draw the widget the first time.
4. Change it with its setters (`set_value()`, `set_text()`, `set_state()`, ...). A setter draws only if something
   changed, so it can be called every frame.

```cpp
#include "widget/progress.h"

vic::widget::progress::config_type cfg = { { 10, 10 }, 100U, 13U, vic::widget::progress::left_to_right,
                                           0, 100, vic::color::red, vic::color::darkgray, vic::color::white };
vic::widget::progress prog(_head, cfg);   // _head is any graphic head (vic::drv&)
prog.init();                              // initial draw
prog.set_pos(50);                         // delta draw: only the changed part of the bar
```

### Redraw behaviour

- Every widget (except `image`) has a public `redraw()` which draws it completely. `init()` calls it.
- A widget draws within a `present_lock()` of its drawing context, so the head is presented once per change.
- Setters draw as little as possible: `progress`, `arc`, `spinner`, `vumeter`, `battery`, `signal`, the fill of `bargauge`,
  the typing and the cursor of `editfield` and a new text of the same version in `qrcode` are delta drawn, `keyboard` draws only the pressed key or the keys changed by shift,
  `list` and `menu` draw only the changed rows, `roller` only the slots whose text changed, `chart` only the
  columns of the changed points or the changed part of a bar, `marquee` only the pixels which change by a step, `msgbox` only the pressed or selected buttons,
  `label`, `checkbox`, `led`, `toggle`, `slider`, `spinbox`, `compass` and `svg` redraw only on a changed value.
- Colors with `color::none` (for example `color_bg` or `color_border`) mean "don't draw this part", the background
  below is left untouched.
- Widgets with `anti_aliasing_enable()` need a head which can read its pixels back (or a background color set in the
  drawing context), see [Anti aliasing](/vic/design/anti-aliasing/).

### Place and visibility

Every widget can be moved and hidden. This is what a [layout](/vic/reference/layout/#widgets) uses to give each
widget its box on the display at hand, and to hide the widgets a small display has no room for.

```cpp
prog.place({ 20, 60, 220, 76 });          // the new box of the widget, nothing is drawn
prog.init();                              // draws it there

prog.show(false);                         // hidden: draws nothing, gets no event and no focus
prog.set_pos(70);                         // the value is kept
prog.show(true);
prog.init();                              // draws it with the value 70
```

- `place(const rect_type& rect)` gives the widget its box. It sets the geometry of the configuration (a rect, origin
  and sizes, or center and radius) and scales the pixel values of the configuration which belong to the outer size,
  e.g. the ring width of a gauge. The widget keeps inside the box. The page of each widget says what its `place()`
  sets and scales. `msgbox` and `editor` arrange themselves over the screen and have no `place()`.
- `place()` draws nothing, and nothing at the old place is erased. Call `init()` afterwards.
- `show(bool on = true)` and `visible()` are functions of the base class. `show()` draws nothing either: after
  `show(true)` call `init()`, after `show(false)` the application clears the place of the widget, if it is not
  drawn over anyway.
- A text which is higher than the box of its widget is drawn over the edge. `label`, `button`, `checkbox`,
  `groupbox` and `textbox` cut a text which is too wide and end it with three dots.

### Canvas sprites for needles and markers

Moving parts are [canvas sprites](/vic/reference/sprite/): the needle of `gauge` and the markers of `bargauge`. A
sprite stores the background below its pixels and restores it when it moves, so moving a needle costs only the needle
pixels and the scale is never redrawn. The template parameter sizes the sprite buffer: `gauge<Needle_Pixels = 256>`,
`bargauge<Marker_Pixels = 32>`.

### Helpers in widget.h

| Name | Description |
|---|---|
| `band_type` | `{ from, to, color }`, a colored value range of a scale, `to` is exclusive. Used by `gauge` and `bargauge`. |
| `event_type` | The input events, see below. |
| `sector_cw(dc, center, ri, ro, a0, a1)` | Draw a ring sector from compass angle `a0` to `a1` (0 is 12 o'clock, clockwise). |
| `erase_edges(dc, center, ri, ro, aa, bg)` | Erase a ring including two pixel of anti aliased halo with `bg`, does nothing if `aa` is false or `bg` is `color::none`. |
| `value_to_angle(value, lower, upper, a_start, a_end)` | Map a value of a range to an angle, rounded to the closest degree. |
| `fit_text(tc, text, width, buf, buf_size)` | Cut a text which is wider than `width` pixels and end it with three dots. Returns `text` if it fits, else `buf`. UTF-8 chars and inline color escapes are not split. |
| `scale_value(value, to, from)` | Scale a pixel value of a configuration with the size of the widget, rounded, a value above 0 stays at least 1. Used by `place()`. |

## Input routing

The widgets are kept in a global chain in creation order (registered by the constructor, removed by the destructor).
The application feeds its input events (touch controller, mouse, encoder button) into the static
`base::event()`, which finds the widget at the position and routes the event to it.

```cpp
static base* event(vertex_type vertex, event_type ev);
```

Finds the widget which contains `vertex`. With overlapping widgets the one created last wins, as it is drawn on top
(for example a LED inside a group box). The widget reacts first (pressed look, toggle, new value), then its event
handler is called. Returns the widget which received the event, `nullptr` if there is no widget at the position.

| `event_type` | Meaning |
|---|---|
| `event_down` | Button / finger down |
| `event_up` | Button / finger up |
| `event_tap` | Short tap (down and up) |
| `event_long_tap` | Long tap |
| `event_next` | Move the focus forward, see [focus and buttons](#focus-and-buttons) |
| `event_prev` | Move the focus backward |

A touch driver typically sends `event_down` on touch, `event_up` on release and then `event_tap` or
`event_long_tap`, depending on the press duration. Sending `event_down` on every move gives a dragging `slider` knob.

```cpp
void set_event_handler(event_handler_type handler, void* arg = nullptr);
```

Set the event handler of the widget, `nullptr` for none. `arg` is passed to the handler. The handler is called by
`event()` after the widget processed the event, so it sees the new state:

```cpp
typedef void (*event_handler_type)(base& widget, vertex_type vertex, event_type ev, void* arg);
```

```cpp
void event_enable(bool enable = true);
```

Enable or disable the event routing to this widget. A disabled widget is transparent for `event()`, the widget below
it receives the event (for example a decoration inside a button). `button` disables its internal `image` this
way.

```cpp
base* find(vertex_type vertex);
```

Hit test: returns the widget at `vertex` (the last created one on overlaps), `nullptr` if none.

```cpp
#include "widget/checkbox.h"

void on_sound(vic::widget::base& w, vic::vertex_type pos, vic::widget::event_type ev, void* arg)
{
  (void)pos; (void)arg;
  if (ev == vic::widget::event_tap) {
    const bool on = static_cast<vic::widget::checkbox&>(w).is_checked();   // already toggled
    (void)on;   // switch the sound on or off
  }
}

cb_sound.set_event_handler(on_sound);   // cb_sound is a vic::widget::checkbox

// in the touch driver, touch_pos is the vic::vertex_type of the touch
vic::widget::base::event(touch_pos, vic::widget::event_down);
vic::widget::base::event(touch_pos, vic::widget::event_up);
vic::widget::base::event(touch_pos, vic::widget::event_tap);
```

Widgets react to these events by themselves:

| Widget | Reaction |
|---|---|
| `button` | `event_down` shows the pressed look, `event_up` releases it |
| `checkbox`, `toggle` | `event_tap` toggles the state |
| `slider` | `event_down` and `event_tap` set the value to the event position |
| `spinbox` | `event_tap` on the minus / plus cell changes the value by `step`, `event_long_tap` by `10 * step` |
| `keyboard` | `event_down` / `event_up` press and release the key, `event_tap` / `event_long_tap` enter it |
| `editor` | Gets the keys of its keyboard: inserts and erases at the cursor of its `editfield`, enter accepts, cancel / long enter restores the text; a tap on the field places the cursor |
| `list` | `event_down` selects the row under the finger (dragging scrolls), `event_tap` / `event_long_tap` select it |
| `menu` | A tap acts on the item like ENTER, a long tap cancels / goes back, in value edit mode taps on the row halves step the value |
| `roller` | Dragging (`event_down` at every move) selects one option per slot height, `event_tap` on an outer slot selects its option |
| `msgbox` | While open it takes every event: `event_down` / `event_up` press and release a button, `event_tap` / `event_long_tap` on a button close the box with its index |
| `textinput` | While open it takes every event: its keyboard and field get theirs like with an `editor`, enter closes the box accepted, cancel / long enter not accepted |
| all others | no own reaction, the event handler is still called (a LED can act as a button) |

The [input example](/vic/examples/input/) operates a complete settings page with a simulated touch.

## Focus and buttons

Displays without a touch are operated by two or more buttons: NEXT moves the focus, ENTER acts like a tap, an optional
PREV moves backward. The button driver has one call, which routes the event to the focused widget instead of a position:

```cpp
static base* focus(event_type ev);
```

- `event_next` / `event_prev` go to the focused widget first, which can move inside (the keys of a `keyboard`, the
  value of a `slider`). If it doesn't take them, or nothing has the focus yet, the focus moves to the next / previous
  widget of the chain (creation order, wraps around) which accepts it. Widgets disabled with `event_enable(false)` are
  skipped.
- All other events (`event_down`, `event_up`, `event_tap`, `event_long_tap`) go to the focused widget as ENTER.
- The event handler is called for every event the widget took, with the vertex `{ -1, -1 }`.
- Returns the focused widget, `nullptr` if nothing has the focus. `has_focus()` tells if a widget has it.
- A focused widget which gets disabled (e.g. a menu covered by an editor page) takes no ENTER, NEXT / PREV move the
  focus on without redrawing it.

```cpp
// button driver: NEXT and ENTER
if (next_pressed)  { vic::widget::base::focus(vic::widget::event_next); }
if (enter_pressed) { vic::widget::base::focus(vic::widget::event_down); }
if (enter_released) {
  vic::widget::base::focus(vic::widget::event_up);
  vic::widget::base::focus(long_press ? vic::widget::event_long_tap : vic::widget::event_tap);
}
```

| Widget | Focus look | NEXT / PREV | ENTER |
|---|---|---|---|
| `button` | Ring in `color_text` 2 pixel inside the rect | Pass the focus on | Pressed look on down / up, tap to the handler, the focus stays |
| `checkbox` | Ring in `color_text` inside the box | Pass the focus on | Toggles, the focus stays |
| `toggle` | Track border in `color_knob` | Pass the focus on | Toggles, the focus stays |
| `slider` | Frame in `color_knob` | Value up / down by 5 % of the range, NEXT wraps from the upper to the lower end | Accepts: the handler gets `event_tap`, the focus moves on |
| `spinbox` | Frame in `color_text` around the value | Value up / down by `step`, NEXT wraps from the upper to the lower end | Accepts: the handler gets the tap, the focus moves on |
| `keyboard` | The focused key is drawn pressed | Next / previous key, past the last / first key the focus moves on | Enters the focused key, the focus stays, enter and cancel move it on |
| `list` | Frame in `color_text` | Next / previous row, past the last / first row the focus moves on (alone it wraps) | Reported to the handler, the focus stays |
| `menu` | Its list | Next / previous item, in value edit mode the value up / down (wraps) | Opens, toggles, edits or accepts the item; long ENTER cancels / goes back |
| `roller` | Frame in `color_text` | Next / previous option, NEXT wraps from the last to the first | Accepts: the handler gets the tap, the focus moves on |
| `msgbox` | Takes the focus at `show()`, the selected button is inverted | Next / previous button, wraps | Closes the box with the selected button, the focus goes back |
| `textinput` | Its keyboard takes the focus at `show()` if a widget had it | Next / previous key, wraps | Enters the focused key, enter / cancel close the box, the focus goes back |
| all others | Not focusable | | |

With NEXT wrapping around, two buttons reach every value of a slider or spinbox. A focus change redraws the two
widgets, moves inside a widget draw only the changed parts. The focus look is drawn in the text or knob color, so it
shows on monochrome displays.

![Focus demo](/vic/media/demo_focus.png)

`demo/demo_focus.cpp` operates a 128 x 64 monochrome display (a 1 bit `framebuffer`) with a rotary knob: a
[menu](/vic/reference/widgets/menu/) with a submenu with OK / Cancel, values and editor pages for a name (QWERTY
keyboard) and a PIN (numeric pad with OK / Cancel buttons). On Windows and with the [SDL head](/vic/heads/sdl/) the mouse wheel turns the knob and a click
presses it (a long click is a long press). Without knob input the demo plays a script.

A rotary knob maps to the focus like this: turn right / left = `event_next` / `event_prev`, press = `event_down`, then
on release `event_up` and `event_tap`, or `event_long_tap` after a long press.

## Widget list

| Widget | Header | Description |
|---|---|---|
| [`arc`](/vic/reference/widgets/arc/) | `widget/arc.h` | Ring which fills with the value, a round progress bar, continuous or segmented |
| [`bargauge`](/vic/reference/widgets/bargauge/) | `widget/bargauge.h` | Linear scale with bands, ticks, fill bar and up to two markers |
| [`battery`](/vic/reference/widgets/battery/) | `widget/battery.h` | Battery symbol with a level from 0 to 100 %, low level color and charging symbol |
| [`button`](/vic/reference/widgets/button/) | `widget/button.h` | Push button with a caption and an optional XPM icon, a soft key |
| [`canvas`](/vic/reference/widgets/canvas/) | `widget/canvas.h` | Area the application draws itself, with a view which scales the drawing into it |
| [`chart`](/vic/reference/widgets/chart/) | `widget/chart.h` | Line, area, bar and point series or xy plot with grid, thresholds and labels |
| [`checkbox`](/vic/reference/widgets/checkbox/) | `widget/checkbox.h` | Box with a check mark and a caption |
| [`compass`](/vic/reference/widgets/compass/) | `widget/compass.h` | Heading up compass rose |
| [`editfield`](/vic/reference/widgets/editfield/) | `widget/editfield.h` | Single line edit field: a text and a cursor, with a mask |
| [`editor`](/vic/reference/widgets/editor/) | `widget/editor.h` | Glues a keyboard to an edit field: enter accepts, cancel restores the text |
| [`gauge`](/vic/reference/widgets/gauge/) | `widget/gauge.h` | Round gauge with bands, ticks and a sprite needle |
| [`groupbox`](/vic/reference/widgets/groupbox/) | `widget/groupbox.h` | Frame with a title cut into the top border |
| [`image`](/vic/reference/widgets/image/) | `widget/image.h` | Arrays of raw pixels (L1, RGB332, RGB555, RGB565, RGB888, ARGB8888), XPM3 images and image files of any format (JPEG, PNG, BMP, GIF, ICO, XPM) with a decoder which is shared by all image widgets |
| [`keyboard`](/vic/reference/widgets/keyboard/) | `widget/keyboard.h` | On-screen keyboard with backspace, enter, cancel, cursor keys, shift and switchable layouts |
| [`label`](/vic/reference/widgets/label/) | `widget/label.h` | Text or numeric readout in a fixed cell |
| [`led`](/vic/reference/widgets/led/) | `widget/led.h` | Round or square indicator |
| [`list`](/vic/reference/widgets/list/) | `widget/list.h` | Scrollable list of rows with a selection, marks, values and a scrollbar |
| [`marquee`](/vic/reference/widgets/marquee/) | `widget/marquee.h` | Line of text which runs through a fixed cell, e.g. on a LED matrix |
| [`menu`](/vic/reference/widgets/menu/) | `widget/menu.h` | Menu tree in flash with submenus, check / radio / value items and OK / Cancel pages |
| [`msgbox`](/vic/reference/widgets/msgbox/) | `widget/msgbox.h` | Modal message box: a caption, an icon, a text and up to four buttons |
| [`progress`](/vic/reference/widgets/progress/) | `widget/progress.h` | Progress bar in four orientations |
| [`qrcode`](/vic/reference/widgets/qrcode/) | `widget/qrcode.h` | QR code of a text, versions 1 to 40, all ECC levels, own encoder |
| [`roller`](/vic/reference/widgets/roller/) | `widget/roller.h` | Vertical value wheel with the selection in the center slot, a date or time picker |
| [`signal`](/vic/reference/widgets/signal/) | `widget/signal.h` | Signal strength: the fan of a WiFi connection or the bars of a cell phone |
| [`slider`](/vic/reference/widgets/slider/) | `widget/slider.h` | Track with a knob |
| [`spinbox`](/vic/reference/widgets/spinbox/) | `widget/spinbox.h` | Numeric value with minus and plus buttons |
| [`spinner`](/vic/reference/widgets/spinner/) | `widget/spinner.h` | Rotating ring segment, a busy indicator |
| [`svg`](/vic/reference/widgets/svg/) | `widget/svg.h` | SVG icons out of the flash, tinted or in their own colors |
| [`toggle`](/vic/reference/widgets/switch/) | `widget/switch.h` | On / off switch with a sliding knob |
| [`textbox`](/vic/reference/widgets/textbox/) | `widget/textbox.h` | Multi line text with word wrap and scrolling |
| [`textinput`](/vic/reference/widgets/textinput/) | `widget/textinput.h` | Modal text input: a caption, an edit field and an on-screen keyboard |
| [`vumeter`](/vic/reference/widgets/vumeter/) | `widget/vumeter.h` | Segmented level meter with color zones or a gradient |
