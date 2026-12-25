---
title: svg
description: Renders SVG icons out of the flash into a box, tinted with one color or in the colors of the document.
sidebar:
  order: 17
---

`svg` renders a SVG document, typically an icon, out of a constant buffer (flash) into a box. The viewBox of the
document is fitted and centered into the box, so the same icon is rendered sharp at every size. The icon can be tinted
with one color, which keeps its anti aliasing and opacity, or it is rendered in its own colors.

The renderer is [SVGIN](https://github.com/mpaland/svgin) (`lib/svg.h`), a renderer for the static subset of SVG Tiny
1.2 without heap, without floating point and without library functions. Its only working memory is a RAM buffer inside
the widget.

![svg widget with Bootstrap Icons](/vic/media/demo_widget_page5.png)

Multicolor icons are rendered in their own colors with `color = color::none`: every path keeps its fill color. The
weather station page of the widget demo uses [Twemoji](https://github.com/jdecked/twemoji) weather icons (Copyright
2019 Twitter, Inc and other contributors, graphics licensed under [CC-BY 4.0](https://creativecommons.org/licenses/by/4.0/)),
their `circle` elements converted once into paths of two arcs for the micro profile:

![svg widget with multicolor Twemoji weather icons](/vic/media/demo_widget_page6.png)

:::note[Micro profile by default]
vic configures SVGIN in `vic_cfg.h` with the **micro profile** `SVG_PROFILE_MICRO`: the smallest renderer with 4 to
5 KB of code for icons out of **filled paths**. Many icon sets are drawn with filled paths only (for example Bootstrap
Icons or Material Icons) and render as they come. Strokes, basic shapes (`rect`, `circle`, ...) and transformations are
left out, the rest of the icon is drawn. Icons with them can be prepared once: an optimizer like
[SVGO](https://github.com/svg/svgo) converts shapes and transformations into paths, the drawing program converts strokes
into outlines. See [icon or micro profile](https://github.com/mpaland/svgin#icon-or-micro-profile) in the SVGIN readme.
:::

## Header

```cpp
#include "widget/svg.h"
```

## Example

![svg example](/vic/widgets/svg.png)

```cpp
#include "widget/svg.h"

// Bootstrap Icons "play-fill", MIT license
static const char icon_play[] = R"(<svg viewBox="0 0 16 16" fill="currentColor"><path d="m11.596 8.697-6.363 3.692c-.54.313-1.233-.066-1.233-.697V4.308c0-.63.692-1.01 1.233-.696l6.363 3.692a.802.802 0 0 1 0 1.393"/></svg>)";

vic::widget::svg<>::config_type cfg = { { 10, 10 }, 32U, 32U, icon_play, sizeof(icon_play) - 1U,
                                        vic::color::green, vic::color::black };
vic::widget::svg<> play(_head, cfg);   // _head is any graphic head (vic::drv&)
play.init();                           // render the icon
play.set_color(vic::color::red);       // tint it red, redrawn only on change
```

An icon which never changes needs no widget afterwards: create it in a block, call `init()` and let it go, the pixels
stay on the screen. `demo/demo_widget.cpp` renders its icon grid this way.

## Configuration

```cpp
template<std::size_t Ram_Size = 512U> class svg;
```

`Ram_Size` is the RAM buffer of the renderer in bytes, a member of the widget. The rasterizer needs 2 byte per pixel of
the width of a path for one row, more rows are rendered at once with more memory. 512 byte render an icon of 48 x 48
pixel. A smaller buffer makes the rendering slower, it never fails.

| Member | Description |
|---|---|
| `origin` | Left/top corner of the box |
| `width` | Width of the box |
| `height` | Height of the box |
| `doc` | SVG document, needs no terminating zero |
| `len` | Length of the document in bytes, `sizeof(doc) - 1U` for a string literal |
| `color` | Tint color: every pixel takes this color, the coverage and the opacity of the document stay. `color::none` renders the colors of the document |
| `color_bg` | Background color, the box is cleared before rendering. `color::none` draws over the background. Set it if the color or the document changes, else the anti aliased edges are blended twice |

The anti aliased edges are blended with the background, so the head needs to read its pixels back (or the drawing
context needs a background color), see [Anti aliasing](/vic/design/anti-aliasing/).

### Profiles

The profile and all other settings of SVGIN are set in the `vic_config.h` of your application, see [Configuration](/vic/reference/config/#svg-renderer).
For more sophisticated icons another profile can be set there, at the price of a bigger code footprint:

| Profile | Code (Cortex-M4) | Renders |
|---|---|---|
| `SVG_PROFILE_MICRO` (default) | 4 to 5 KB | Paths and groups with a fill color, fill rule and opacity |
| `SVG_PROFILE_ICON` | 20 to 27 KB | ... and basic shapes, strokes with caps and joins, transformations: icons as they come, also stroked line icons |
| none (complete renderer) | 28 to 38 KB | ... and gradients, dashes, `use`, `switch`, `style` attribute, all opacities |

Single features can be switched off on top of a profile, see the
[SVGIN readme](https://github.com/mpaland/svgin#a-small-renderer).

## Member functions

### Constructor

```cpp
svg(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration, copied. The document must stay valid |

### init

```cpp
virtual void init() final;
```

Render the document the first time.

### place

```cpp
void place(const rect_type& rect);
```

Give the widget its place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part: `origin`, `width` and
`height` are set to the rect, the document is fitted and centered into this box. Nothing is drawn, `init()` draws the
widget there.

| Parameter | Description |
|---|---|
| `rect` | The new place of the widget |

### redraw

```cpp
void redraw();
```

Clear the box with `color_bg` (if set) and render the document.

### set_document

```cpp
void set_document(const char* doc, std::size_t len);
```

Set a new document, redrawn only on change.

| Parameter | Description |
|---|---|
| `doc` | SVG document, needs no terminating zero |
| `len` | Length of the document in bytes |

### set_color

```cpp
void set_color(color::value_type color);
```

Set the tint color, redrawn only on change. `color::none` renders the colors of the document.

### result

```cpp
::svg::result_type result() const;
```

Result of the last rendering: `::svg::complete` (0) if the document was rendered completely, else a bit mask of
`::svg::limit_ram`, `limit_depth`, `limit_dash`, `limit_work`, `aborted` or `no_document` (the buffer has no `svg`
element).

## Events

The hit area is the box. `svg` has no own event reaction, an event handler set with `set_event_handler()` is called.
See [input routing](/vic/reference/widgets/#input-routing).
