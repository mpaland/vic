---
title: Layout
description: vic::layout, one screen design for every display. Sizes in physical units, parts which stay or go by the room of the screen, worked out by the compiler.
sidebar:
  order: 6
---

The layout engine (`layout.h`, namespace `vic::layout`) lets one screen design run on every display, from a
172 x 172 pixel panel to an 800 x 480 pixel one. A screen is described once, as an outline of boxes and parts. For a
given display the engine decides what stays and what goes, and where every part is. A big screen shows more, a small
one shows what must be there.

The engine is a pure function of the design, the size of the display and its pixel density. Nothing is resized at
run time. With C++14 and a display whose size is a constant, the compiler works the layout out: the result is a
constant, and no engine code gets into the program.

![Layout demo](/vic/media/demo_layout.png)

```cpp
#include "layout.h"
```

## The idea

All sizes of a design are in **units of 0.2 mm**. A text of 12 units is 2.4 mm high on every panel, whatever its
pixels are. Five rules do the rest:

1. **Density.** The head states the pixels per inch of its panel. The engine turns units into pixels. On a 4.3"
   480 x 272 panel one unit is one pixel, on a 1.3" 240 x 240 panel one unit is two pixels.
2. **Minimum size.** Every part has a minimum width and height: the size it needs to make sense.
3. **What stays and what goes.** A part is required unless it is marked `optional(n)`. Optional parts come in the
   order 1, 2, 3 ... as long as everything still fits at its minimum size. A part which does not fit is left out,
   and the next number gets its try. Parts with the same number come together or not at all.
4. **Spare room.** Room which is left over goes to the parts marked `grow()`. All other parts keep their minimum
   size.
5. **Tight screens.** If even the required parts do not fit, the parts with a `least()` size shrink down to it,
   and no optional part comes. A text has no `least()` size, so it never shrinks. If that is still not enough,
   the design does not fit this screen: `fits()` is false.

## A first page

A weather page: three big gauges on a big screen, one gauge on a small screen.

```cpp
#include "layout.h"

enum { PLACE, HOUR1, HOUR2, HOUR3, CLOCK, TEMP_DIAL, TEMP_TITLE, TEMP_VALUE, LIGHT_DIAL, LIGHT_TITLE, LIGHT_VALUE,
       BARO_DIAL, BARO_TITLE, BARO_VALUE, CREDIT };

// the design: one function for every screen, sizes in units of 0.2 mm
constexpr vic::layout::design<24> weather_design(std::int16_t width, std::int16_t height, std::uint16_t density)
{
  vic::layout::design<24> ui(width, height, density);   // the screen: a column, top to bottom
  ui.margin(4);
  ui.gap(4);

  ui.row().optional(1);                        // header
    ui.add(PLACE, 70, 12).grow(2);
    ui.add(HOUR1, 40, 34).optional(5);
    ui.add(HOUR2, 40, 34).optional(6);
    ui.add(HOUR3, 40, 34).optional(7);
    ui.add(CLOCK, 50, 16).grow();
  ui.end();
  ui.auto_row().grow();                        // the gauges: side by side, on a portrait screen stacked
    ui.column().grow();                        // temperature: always there
      ui.add(TEMP_DIAL,  120, 120).least(50, 50).grow();   // 24 mm, on a tight screen down to 10 mm
      ui.add(TEMP_TITLE,  60,  10).optional(4);
      ui.add(TEMP_VALUE,  60,  12);
    ui.end();
    ui.column().optional(2).grow();            // lightning: only with room for a 24 mm dial
      ui.add(LIGHT_DIAL, 120, 120).grow();
      ui.add(LIGHT_TITLE, 60,  10).optional(4);
      ui.add(LIGHT_VALUE, 60,  12);
    ui.end();
    ui.column().optional(3).grow();            // barometer: the same
      ui.add(BARO_DIAL,  120, 120).grow();
      ui.add(BARO_TITLE,  60,  10).optional(4);
      ui.add(BARO_VALUE,  60,  12);
    ui.end();
  ui.end();
  ui.add(CREDIT, 80, 10);                      // required

  ui.apply();                                  // decides what stays and where everything goes
  return ui;
}
```

`add(id, minimum width, minimum height)` adds a part. The id is a number of the application, usually an enum. The
indentation is only for the reader: a box takes all parts up to its `end()`. `design<24>` has room for 24 parts
and boxes.

The page of a board is a constant. The screen facts come from the head type:

```cpp
// the head of this board: 240 x 240 pixels, 261 pixels per inch (the last parameter)
typedef vic::head::MIPI_DCS<vic::head::MIPI_DCS_ST7789, 240U, 240U, vic::drv::orientation_0,
                            false, true, false, 0U, 0U, 261U> lcd_type;

static constexpr vic::layout::design<24> page = weather_design(lcd_type::width, lcd_type::height, lcd_type::density);
static_assert(page.fits(), "weather page: the required parts do not fit this screen");

if (page.shown(LIGHT_DIAL)) {                  // a constant: the compiler removes the code of a part which never comes
  const vic::rect_type r = page.rect(LIGHT_DIAL);
  // ...
}
```

## What stays and what goes

This is what the weather design gives on nine displays:

| Display | Pixels, size | Density | 12 units | Gauges | Dial | Also shown |
|---|---|---|---|---|---|---|
| ESP32-C6-LCD-1.3 | 240 x 240, 1.3" | 261 | 25 px | 1 | 162 px (tight) | - |
| ESP32-C6-LCD-1.47 | 172 x 320, 1.47" | 247 | 23 px | 1 | 156 px (tight) | - |
| the same, turned | 320 x 172 | 247 | 23 px | 1 | 98 px (tight) | - |
| M5Stack CoreS3 | 320 x 240, 2.0" | 200 | 19 px | 1 | 181 px (tight) | - |
| STM32F429I-DISCO | 240 x 320, 2.4" | 167 | 16 px | 1 | 203 px | header, one hour, title |
| Pico Display 2.8 | 320 x 240, 2.8" | 143 | 14 px | 2 | 136 px each | header, three hours, titles |
| STM32F746G-DISCO | 480 x 272, 4.3" | 128 | 12 px | 3 | 154 px each | header, three hours, titles |
| ESP32-P4 4.3" | 480 x 800, 4.3" | 217 | 21 px | 3, stacked | 210 px each | header |
| a 7" panel | 800 x 480, 7.0" | 133 | 13 px | 3 | 261 px each | header, three hours, titles |

"Tight" is rule 5: the 24 mm dial does not fit, so it shrinks and no optional part comes. The two 320 x 240 displays
differ: the 2.0" one shows one gauge and the 2.8" one shows two. The pixels are the same, the physical size is not.

How the order works:

- `optional(n)`: parts come in the order of their numbers, not in the order of the design. In the example the
  header comes first (1), then the second gauge (2), the third (3), the titles (4), then the hours (5, 6, 7).
- A part which does not fit is left out, and the next number is tried. So a small part with a high number can come
  while a big part with a lower number stays out.
- Parts with the same number come together or not at all, like the three titles (4): no gauge has a title while
  another one has none.
- A box marked `optional(n)` comes or goes as a whole, with its required parts. An optional part inside it comes
  later, at its own number, and never before its box.
- A box without a shown part vanishes, together with its gap.

`when(condition)` is for reasons other than room. A part or box is only there when the condition holds:

```cpp
ui.row().optional(2).when(touch);              // three buttons, only on a board with touch
  ui.add(PREV, 36, 24).grow();
  ui.add(PLAY, 36, 24).grow();
  ui.add(NEXT, 36, 24).grow();
ui.end();
```

`touch` is a parameter of the design function. With a constant the compiler still works everything out.

## Spare room and tight screens

- `grow(share)`: the part takes spare room along the direction of its box. A part with `grow(2)` gets twice the
  room of a part with `grow()`. Without any `grow()` the room stays empty at the end of the box.
- `most(width, height)`: the part does not get bigger than this, the other growing parts take the rest. Across the
  direction of its box a part gets the full size of the box, with `most()` it is centered there. 0 is no limit.
- `space()`: empty room. `ui.space().grow()` between two parts pushes them apart.
- `least(width, height)`: the part may shrink down to this size on a screen where the required parts do not fit at
  their minimum sizes. What is missing is taken from all parts with a least size, in the ratio of what each can
  give.
- `fits()` is false if the required parts do not fit even at their least sizes. `need_width()` and `need_height()`
  give the size they need, in pixels.
- `pad(units)`: room between the edge of a box and its parts.

```cpp
ui.row();
  ui.add(TITLE, 80, 16).grow();
  ui.add(ICON,  16, 16).most(16, 16);          // stays 16 x 16, centered in the height of the row
ui.end();
```

## Boxes

The screen itself is a column. Boxes can be nested as deep as `N` of `design<N>` allows.

| Box | What it does |
|---|---|
| `row()` | Parts side by side, left to right |
| `column()` | Parts one below the other |
| `auto_row()` | A row on a landscape screen (width >= height), a column on a portrait screen |
| `auto_column()` | The other way round |
| `pick()` | Shows one of its children: the first one with which the design still fits |
| `grid(id, tile_w, tile_h)` | One part which is cut into equal tiles, as many as fit |

A box needs the sum of its shown parts and the gaps between them along its direction, and the largest part across
it. A box can have an id, e.g. `ui.column(PANEL)`: then `rect(PANEL)` is its place, for a backdrop.

### pick: this or that

```cpp
ui.pick();
  ui.add(DATE_LONG,  200, 14);                 // Friday, 25 December
  ui.add(DATE_SHORT,  60, 14);                 // 25.12.
ui.end();

const char* const date = page.shown(DATE_LONG) ? long_date : short_date;
```

The children are tried in their order, and the first one with which the design fits is taken. If none fits, the last
one is taken. A child can be a box. A required pick box is settled before the optional parts, so a long variant can
cost an optional part its place. A pick box with `optional(n)` is settled at its number, after the parts with
lower numbers.

### grid: tiles that wrap

```cpp
ui.grid(GENRES, 60, 40).grow();                // tiles of at least 12 x 8 mm, as many as fit

for (std::uint16_t i = 0U; (i < page.tiles(GENRES)) && (i < genre_count); ++i) {
  genre_button[i].place(page.tile(GENRES, i)); // 7 columns on a 480 pixel screen, 2 on a 172 pixel screen
}
```

A grid is one part of the design. After `apply()` its box holds as many columns and rows of the tile size as fit, and
the tiles share the box equally. `tiles()`, `columns()` and `rows()` give the counts, `tile(id, index)` gives the
place of a tile, row by row from the left top. The gap of the design is between the tiles too. The fewest columns
and rows (`grid(id, w, h, columns, rows)`, default 1 x 1) are the minimum size of the grid. A grid shows only the
tiles which fit: the application pages through the rest.

## Widgets

Every widget has `place(rect)`, which gives it its box, and `show(bool)`, which hides it. `vic::layout::place()`
binds a widget to a part with one line:

```cpp
vic::layout::place(page, TITLE,  title);       // places the widget if the part is shown, hides it if not
vic::layout::place(page, ARTIST, artist);
vic::layout::place(page, SEEK,   seek);

title.init();                                  // as always, a hidden widget draws nothing
artist.init();
seek.init();
```

- `place()` of a widget sets its geometry and draws nothing. `init()` draws the widget at its place.
- A widget keeps inside its box at every size. Pixel values of its configuration which belong to its outer size are
  scaled with it, e.g. the ring width and the needle of a `gauge`. The page of each widget says what its `place()`
  sets and scales.
- A round widget (`gauge`, `arc`, `compass`, `led`, `spinner`) sits in the center of its box, its radius is half of
  the smaller side.
- `label`, `button`, `checkbox`, `groupbox` and `textbox` cut a text which is wider than their box and end it with
  three dots.
- An `image` keeps no picture: the application draws it with `render_image(page.rect(id), ...)`, which fits it into
  the box.
- A hidden widget draws nothing, gets no event and no focus. Its values can still be set.
- Other pixel values of a configuration come from `page.px(units)`: a font height, a corner radius, the row height
  of a list.

For an area which the application draws itself, the design gives the rect: `page.rect(id)`. The
[`canvas`](/vic/reference/widgets/canvas/) widget is such an area as a widget: it is placed and hidden like the
others, takes touch events and calls a draw handler. It is also the backdrop of a box:

```cpp
ui.column(PANEL).pad(4);                       // a box with an id
  // ...
ui.end();

vic::layout::place(page, PANEL, backdrop);     // backdrop is a vic::widget::canvas
```

## Drawings that scale

A drawing which is made of lines and discs at fixed places scales with a `view`. The view maps the coordinates of
the drawing, made for an area of its own size, into the box of a part. It uses one scale for both directions and
centers the drawing, so the drawing keeps its shape.

```cpp
ui.add(RECORD, 100, 100).least(60, 60).grow(); // 20 mm, on a tight screen down to 12 mm

// the drawing is made for an area of 128 x 128
static constexpr vic::layout::view record = page.view(RECORD, 128, 128);

void draw_record(vic::dc& dc, const vic::layout::view& v)
{
  dc.set_color(vic::color::gray02);
  dc.disc({ v.x(64), v.y(64) }, static_cast<std::uint16_t>(v.len(60)));    // the record
  dc.set_color(vic::color::red);
  dc.disc({ v.x(64), v.y(64) }, static_cast<std::uint16_t>(v.len(18)));    // its label
}
```

`x()` and `y()` turn a place of the drawing into a pixel of the screen, `len()` turns a length (a radius, a pen
width, a text height). The results are plain numbers, so they work with the `dc` functions, with a widget
configuration and with a renderer of the application. vic has no clip rectangle: a drawing stays inside the area it
is made for by itself.

## Density and fonts

The density is a property of the head. Every graphic head which is a screen of its own has it as its last template
parameter, `Density`, in pixels per inch. The default is 127: one unit is one pixel.

```cpp
typedef vic::head::MIPI_DCS<vic::head::MIPI_DCS_ST7789, 240U, 240U, vic::drv::orientation_0,
                            false, true, false, 0U, 0U, 261U> lcd_type;

lcd_type::width;                               // 240, constants of the head type
lcd_type::height;                              // 240
lcd_type::density;                             // 261
head.screen_density();                         // 261, of any vic::drv& at run time
```

- `vic::layout::density(width, height, diagonal)` gives the pixels per inch out of the pixels and the diagonal in
  hundredths of an inch: `density(172, 320, 147)` is 247. It is a constant expression, so it can be the template
  argument.
- A `framebuffer` and a `burnin_guard` take the density of the head they are bound to, a `multihead` that of its first head. So the density
  is stated once, at the panel. These three have the constants `width` and `height` only: for a page constant take
  the density of the panel type.
- With C++11 and C++14 pass the constants by value, as in the examples. They have no definition outside of the
  class.
- An application which is read from farther away passes a higher density to its design, and everything gets bigger.

**Fonts.** A text must have the same physical size on every panel, so its font scales with the density.
[`vic::font::sized`](/vic/reference/fonts/#a-vector-font-at-a-given-size) is a vector font at a given pixel height,
as a font of its own. Every widget takes it in its configuration:

```cpp
static const vic::font::Montserrat_vec montserrat;
static const vic::font::sized text_font (montserrat, page.px(12));   // 12 units = 2.4 mm on every panel
static const vic::font::sized small_font(montserrat, page.px(10));
```

A bitmap font has one size. A part with a bitmap font, or with a picture of a fixed pixel size, is sized in pixels:

```cpp
ui.add(LOGO, 64, 64).pixels();                 // 64 x 64 pixels on every panel
```

## Compile time and run time

Every function of the engine is `constexpr` from C++14 on. A design function with constant arguments is worked out
by the compiler:

- No engine code is in the program, and nothing runs at start.
- `static_assert(page.fits(), ...)` stops the build of a board whose screen is too small for the required parts.
- `page.shown()`, `page.rect()` and `page.px()` are constants. Code behind `if (page.shown(...))` for a part which
  a board never shows is removed.
- A design with more parts than `N` stops the build, the error names `too_many_parts`. An `end()` without a box
  names `end_without_box`.

The same design function runs at run time too, with the facts of a `vic::drv&`. This is for a program which does not
know its display at build time, like a PC demo which steps through screens, and for C++11, where `constexpr` is
left out:

```cpp
const vic::layout::design<24> page = weather_design(static_cast<std::int16_t>(head.screen_width()),
                                                    static_cast<std::int16_t>(head.screen_height()),
                                                    head.screen_density());
if (!page.fits()) {
  // need_width() and need_height() say what is missing
}
```

At run time a part beyond `N` is dropped and `fits()` is false. A design object takes 36 bytes per part and box.

`vic::layout::outline(page, dc)` draws the edge of every shown part and box with the pen of a drawing context. It
answers the question "why is this part not there, and where is everything".

## Command reference

### design

`template<std::size_t N> class design`: `N` is the highest number of parts and boxes, up to 250.

| Function | Description |
|---|---|
| `design(width, height, density = 127)` | A design for a screen of `width` x `height` pixels with `density` pixels per inch |
| `design(const rect_type& area, density = 127)` | A design for a part of the screen: a page above a tab bar, a dialog, the square inside a round display. The results are in screen coordinates |
| `void margin(units)` | Room around the design |
| `void gap(units)` | Room between two parts of a box, and between the tiles of a grid |
| `part& add(id, min_w, min_h)` | A part with its minimum size in units |
| `part& space()` | Empty room |
| `part& row(id = no_id)` | A box, parts left to right, up to `end()` |
| `part& column(id = no_id)` | A box, parts top to bottom |
| `part& auto_row(id = no_id)` | A row on a landscape screen, a column on a portrait screen |
| `part& auto_column(id = no_id)` | A column on a landscape screen, a row on a portrait screen |
| `part& pick(id = no_id)` | A box which shows one of its children |
| `part& grid(id, tile_w, tile_h, columns = 1, rows = 1)` | One part, cut into equal tiles of at least the given size |
| `void end()` | Closes the open box |
| `void apply()` | Decides what stays and where everything goes. Call it once, after the last part |
| `bool fits() const` | False if the required parts do not fit, or the design has more parts than `N` |
| `std::int16_t need_width() const` | Width the required parts need at least, in pixels |
| `std::int16_t need_height() const` | Height the required parts need at least, in pixels |
| `bool shown(id) const` | True if the part or box is shown |
| `rect_type rect(id) const` | Its place in pixels, an empty rect if it is not shown |
| `std::int16_t px(units) const` | Units to pixels, a size above 0 is at least 1 pixel |
| `view view(id, design_w, design_h) const` | A scaled drawing in the box of a part |
| `std::uint16_t tiles(id) const` | A grid: the number of its tiles, 0 if it is not shown |
| `std::uint16_t columns(id) const` | A grid: the number of its columns |
| `std::uint16_t rows(id) const` | A grid: the number of its rows |
| `rect_type tile(id, index) const` | A grid: the place of a tile, an empty rect beyond `tiles()` |
| `std::uint8_t size() const` | Number of parts and boxes of the design |
| `bool shown_at(index) const` | Like `shown()`, by the number of the part or box in the design |
| `rect_type rect_at(index) const` | Like `rect()`, by that number |

All sizes are `std::int16_t`, ids are `std::uint8_t` (0 to 254), the density is `std::uint16_t`.

### part

The functions which add a part or box return it, for its settings. They can be chained:
`ui.add(COVER, 60, 60).optional(4).grow();`

| Function | Description |
|---|---|
| `part& optional(number)` | The part is not required. Number 1 comes first, parts with the same number come together |
| `part& grow(share = 1)` | The part takes spare room, in the ratio of the shares |
| `part& least(width, height)` | The part may shrink down to this size on a tight screen |
| `part& most(width, height)` | The part does not get bigger than this size, 0 is no limit |
| `part& when(condition)` | The part or box is only there when the condition holds |
| `part& pixels()` | The sizes of this part are pixels, not units |
| `part& pad(units)` | A box: room between its edge and its parts |

### view

| Function | Description |
|---|---|
| `view(const rect_type& box, design_w, design_h)` | The area of `design_w` x `design_h`, fitted into the box with one scale and centered |
| `std::int16_t x(v) const` | An x place of the drawing as a pixel of the screen |
| `std::int16_t y(v) const` | A y place of the drawing as a pixel of the screen |
| `std::int16_t len(v) const` | A length of the drawing in pixels, a length above 0 is at least 1 |
| `rect_type rect() const` | Where the drawing lands in the box |

### Free functions

| Function | Description |
|---|---|
| `void place(const design<N>& page, id, Widget& widget)` | Binds a widget to a part: `show()` it, and `place()` it if the part is shown |
| `std::uint16_t density(width, height, diagonal)` | Pixels per inch out of the pixels and the diagonal in hundredths of an inch |
| `void outline(const design<N>& page, Context& context)` | Debug aid: draws the edge of every shown part and box with `context.rectangle()` |

## Limits

- **Minimum sizes are numbers.** A text is not measured, the minimum width of a text part is what the application
  expects its text to need. A text which is too wide for its widget is cut: with three dots by `label`, `button`,
  `checkbox`, `groupbox` and `textbox`, at the edge by the other widgets.
- **A text does not grow with spare room.** A clock which should fill its box takes its font height from
  `page.rect(CLOCK)`.
- **Only vector fonts scale.** A vector font costs flash (Montserrat: about 11 KB with ASCII only, about 27 KB
  complete). A small MCU stays with bitmap fonts and sizes their parts with `pixels()`.
- **A text part needs the height of its font.** A text which is higher than its box is drawn over the edge.
- **A change of the layout at run time redraws the whole area.** A widget which gets hidden does not erase itself.
- **No scrolling.** Required parts which do not fit stop the build. A long form needs the `list` widget or pages.
- **`auto_row()` knows landscape and portrait only**, a square screen is landscape. For a strip display such as
  1280 x 400 the design function uses a plain `if` on width and height.
- **A page constant can land in the flash** (36 bytes per part and box) when code reads it at run time with a part
  id which is not a constant. The engine code itself does not.
- **At run time a design is on the stack**: `design<24>` takes about 960 bytes. A board with 2 KB of RAM uses the
  compile time path.
- **A `multihead` of unlike panels has one density**, that of its first head.
- **Text heads** (`HD44780`, `seven_segment`, `BA6x`, `windows_text`) have no density and no layout.
