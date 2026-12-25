---
title: chart
description: Line, area, bar and point series over the point index or as xy plot, with grid, threshold lines and labels, streaming with push() and delta drawn.
sidebar:
  order: 5.5
---

`chart` draws series of values: lines, areas, bars (side by side or stacked) and points, over the point index or as
xy plot. It has a grid, threshold lines, value labels at the grid lines and category labels below the plot. Values
are pushed as a stream (scrolling, sweeping like an oscilloscope or as xy trail) or set directly. The chart holds
its values (`Max_Points * Max_Series` int16 in the object, no heap), so every change draws only the pixels which
change: a sweep sample is a few columns, a changed bar only the difference.

![chart widget: a sweep with area and alarm threshold, an xy plot, stacked bars with day labels and a scrolling line](/vic/media/demo_widget_page11.png)

## Header

```cpp
#include "widget/chart.h"
```

## Example

![chart example](/vic/widgets/chart.png)

```cpp
#include <cmath>
#include "widget/chart.h"
#include "font/LCD_6x10.h"

static vic::font::LCD_6x10 font;
typedef vic::widget::chart<> chart_type;       // the series and config types are the same for all sizes

static const chart_type::series_type series[] = {
  { chart_type::LINE | chart_type::AREA, vic::color::cyan,   1U },     // temperature: line with area
  { chart_type::LINE,                    vic::color::yellow, 2U }      // humidity: 2 pixel line
};
static const chart_type::threshold_type alarm[] = { { 80, vic::color::red } };

chart_type::config_type cfg = { { 8, 20, 202, 106 }, chart_type::sweep,    // rect, mode
                                0, 100, 0, 0,                              // y range, x range (xy only)
                                series, 2U, false,                         // series, series_count, stacked
                                5U, 3U, alarm, 1U,                         // div_x, div_y, thresholds
                                &font, 0U, nullptr, 0U,                    // label font, decimals, x labels
                                vic::color::gray04, vic::color::white,     // color_grid, color_text
                                vic::color::black, vic::color::gray08 };   // color_bg, color_border
vic::widget::chart<120U, 2U> temp(_head, cfg);   // 120 points of 2 series, 480 byte values
temp.init();
temp.anti_aliasing_enable();

for (int i = 0; i < 100; ++i) {
  const std::int16_t sample[2] = { static_cast<std::int16_t>(40 + 25 * std::sin(i * 0.12)),
                                   static_cast<std::int16_t>(65 + 20 * std::cos(i * 0.07)) };
  temp.push(sample, 2U);                         // one sample of both series, the sweep wraps at 120
}
```

Bars with day labels, stacked:

```cpp
static const chart_type::series_type parts[] = {
  { chart_type::BAR, vic::color::blue, 0U }, { chart_type::BAR, vic::color::green, 0U } };
static const char* const days[] = { "Mo", "Tu", "We", "Th", "Fr", "Sa", "Su" };
chart_type::config_type bars_cfg = { { 8, 130, 202, 194 }, chart_type::sweep, 0, 30, 0, 0, parts, 2U, true,
                                     0U, 1U, nullptr, 0U, &font, 0U, days, 7U,
                                     vic::color::gray04, vic::color::white, vic::color::black, vic::color::gray08 };
vic::widget::chart<7U, 2U> week(_head, bars_cfg);
week.init();
static const std::int16_t night[7] = { 6, 7, 5, 8, 6, 4, 5 };
week.set_values(0U, night, 7U);                  // copied, only the changed bars are drawn
week.set_value(1U, 3U, 12);                      // Th of series 1 is 12
```

An xy plot: series 0 holds the x values of the other series.

```cpp
static const chart_type::series_type xy_series[] = {
  { 0U, vic::color::none, 0U },                  // x values, not drawn
  { chart_type::LINE | chart_type::POINT, vic::color::green, 1U } };
chart_type::config_type xy_cfg = { { 218, 20, 312, 106 }, chart_type::xy, -100, 100, -100, 100, xy_series, 2U, false,
                                   3U, 3U, nullptr, 0U, nullptr, 0U, nullptr, 0U,
                                   vic::color::gray04, vic::color::white, vic::color::black, vic::color::gray08 };
vic::widget::chart<64U, 2U> loop(_head, xy_cfg);
loop.init();
const std::int16_t p[2] = { x, y };
loop.push(p, 2U);                                // appended, the oldest point drops
```

## Template parameters

| Parameter | Default | Meaning |
|---|---|---|
| `Max_Points` | 64 | Points of every series (at least 2), the x resolution of the chart |
| `Max_Series` | 2 | Maximum number of series |

The values take `Max_Points * Max_Series * 2` byte. All sizes share the types of `chart_base`, so
`vic::widget::chart<>::series_type` and `chart<>::config_type` fit every chart.

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Widget rect incl. the labels (right/bottom exclusive) |
| `mode` | `mode_type` | What `push()` does: `shift`, `sweep` or `xy`, see below |
| `range_lower` | `std::int16_t` | Lower limit of the y range |
| `range_upper` | `std::int16_t` | Upper limit of the y range |
| `x_lower` | `std::int16_t` | Lower limit of the x range, `xy` mode only |
| `x_upper` | `std::int16_t` | Upper limit of the x range, `xy` mode only |
| `series` | `const series_type*` | Series, must stay valid |
| `series_count` | `std::uint8_t` | Number of series (up to `Max_Series`), in `xy` mode incl. the x series 0 |
| `stacked` | `bool` | `true`: the bar series are stacked, `false`: side by side |
| `div_x` | `std::uint8_t` | Vertical grid lines between the edges, 0 for none |
| `div_y` | `std::uint8_t` | Horizontal grid lines between the edges, 0 for none |
| `thresholds` | `const threshold_type*` | Horizontal threshold lines, `nullptr` for none, must stay valid |
| `threshold_count` | `std::uint8_t` | Number of threshold lines |
| `font` | `const font::font_type*` | Label font, `nullptr` for no labels, must stay valid |
| `decimals` | `std::uint8_t` | Decimals of the value labels: 270 with 1 decimal is "27.0" |
| `x_labels` | `const char* const*` | UTF-8 labels below the plot, `nullptr` for none, must stay valid |
| `x_label_count` | `std::uint8_t` | Number of x labels |
| `color_grid` | `color::value_type` | Grid color, `color::none` for no grid |
| `color_text` | `color::value_type` | Label color |
| `color_bg` | `color::value_type` | Plot and label background |
| `color_border` | `color::value_type` | Plot frame, `color::none` for no frame |

`series_type`:

| Member | Type | Meaning |
|---|---|---|
| `style` | `std::uint8_t` | Combination of `LINE`, `AREA`, `BAR` and `POINT` |
| `color` | `color::value_type` | Series color |
| `width` | `std::uint8_t` | Line pen width and point radius (0 is a one pixel point), bars are sized by their slot |

`threshold_type` is `{ value, color }`, a horizontal line at the y value.

- `LINE` connects the points, `AREA` fills between the line and the baseline in the series color mixed 25 % into
  `color_bg`, `BAR` is a bar from the baseline to the value, `POINT` a disc. `LINE | POINT` of width 1 is a thin line
  with dots of 3 pixel.
- The baseline is 0, clamped into the range: negative values go down. Values outside the range are drawn at the edge.
- `NONE` (-32768) is no value: it is not drawn and breaks the line. All values start as `NONE`.
- The points are spread from the left to the right edge of the plot. With bar series every point is in the center of
  its slot, a line series then runs over the bar centers. The bars of a slot take 3/4 of it, side by side or stacked
  (positive values up, negative values down).
- With a `font` the value labels stand left of the plot at every horizontal grid line incl. top and bottom, right
  aligned; the column is as wide as the wider of the formatted range limits. With `x_labels` a text row is below the
  plot: one label per point if `x_label_count` is `Max_Points`, else the labels are spread evenly from the first to
  the last point (e.g. "-60 s", "-30 s", "now" under a line).
- The plot keeps a margin of half the pen width or the point radius plus one pixel inside its frame, so the lines and
  points at the range limits are not cut.
- Drawing order: background, areas, grid, thresholds, bars, lines, points. The grid stays visible over the areas.
- `color_bg` `color::none` draws onto the background, but then the chart can't erase old values: use it only for
  charts which are drawn once.

## Modes of push()

| Mode | Behavior | Drawing |
|---|---|---|
| `shift` | The new values enter at the right, all values move one point to the left | The plot is redrawn |
| `sweep` | The values are written from left to right and wrap around, the point after the newest one is cleared to `NONE` as gap which shows the write position | Only the changed points |
| `xy` | Series 0 holds the x values of the other series, the new point is appended, the oldest one drops (`BAR` and `AREA` are not used) | Only the new and the dropped segments |

`sweep` suits slow displays without a framebuffer: a sample costs a few columns. `shift` redraws the plot within one
`present_lock()`, on a framebuffer head this is one present.

## Member functions

### Constructor

```cpp
chart(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration params |

### init / redraw

```cpp
virtual void init() final;
void redraw();
```

Draw the widget: labels, frame and plot.

### push

```cpp
void push(std::int16_t value);
void push(const std::int16_t* values, std::uint8_t count);
```

Push one sample of all series, see the modes above. `values` holds the values from series 0 on (in `xy` mode the x
value first), series without a value get `NONE`. `push(value)` is the short form of a single series chart.

### set_value / get_value

```cpp
void set_value(std::uint8_t series, std::uint16_t index, std::int16_t value);
std::int16_t get_value(std::uint8_t series, std::uint16_t index) const;
```

Set or get one value. `index` 0 is the left point (`shift`, `sweep`) or the oldest point (`xy`). Only the pixels
which change are drawn: the segments to the neighbors of a line, the difference of a bar. `get_value()` returns
`NONE` for an invalid index.

### set_values

```cpp
void set_values(std::uint8_t series, const std::int16_t* values, std::uint16_t count);
```

Set the first `count` values of a series (copied). Every run of changed values is drawn at once.

### clear

```cpp
void clear();
```

Set all values to `NONE` and redraw the plot.

### set_range

```cpp
void set_range(std::int16_t lower, std::int16_t upper);
```

Set a new y range (lower < upper) and redraw, the labels and the label column follow the new range.

### anti_aliasing_enable

```cpp
void anti_aliasing_enable(bool enable = true);
```

Anti aliased lines and points, takes effect with the next drawing.

### place

```cpp
void place(const rect_type& rect);
```

Give the chart a new rect, e.g. the box of a [layout](/vic/reference/layout/#widgets) part: `rect` is set, plot and
labels are laid out anew in it. Pen widths, point radii and the font stay. A rect which has no room for the labels
beside a plot shows the plot only. Nothing is drawn, `init()` draws the widget there.

| Parameter | Description |
|---|---|
| `rect` | The new rect of the widget incl. the labels |

## Events

The hit area is `rect`. The chart has no own reaction, the event handler is still called. It is not focusable.
See [input routing](/vic/reference/widgets/#input-routing).
