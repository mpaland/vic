---
title: Burn-in protection
description: A thermostat on an OLED with shift, screen saver and wear map, protected by the burnin_guard head.
sidebar:
  order: 10
---

`demo_burnin.cpp` shows a room thermostat on a 128 x 64 OLED behind the [`burnin_guard`](/vic/heads/burnin-guard/) head. The OLED is a
`memory` head which is drawn enlarged into the window, so the demo needs no hardware. The time runs faster.

![Burn-in protection demo](/vic/media/demo_burnin.gif)

1. **In use**: the picture moves by one pixel per minute over a border of 2 pixels, shown in blue here. The small grid shows the
   position, the enlarged corner shows how the border changes.
2. **Not used**: after 5 minutes the display is dimmed and shows a screen saver, after 20 minutes it is off. A touch wakes it up.
3. **Wear maps** of two displays with the same screen, black = not worn, yellow = most worn. Without the guard every
   line of the picture is burnt in sharply. With it the wear is much lower, because the display is dark most of the time, and
   its edges are soft, because the picture moves.

## Guard and screen saver

```cpp
#include "dc.h"
#include "head/SSD1306.h"
#include "head/burnin_guard.h"

typedef vic::head::burnin_guard<128, 64, 2, 2> guard_type;

void draw_screen(guard_type& guard)
{
  vic::dc dc(guard);
  dc.present_lock();
  dc.cls();
  dc.set_color(vic::color::white);
  dc.rectangle({ 0, 47, 124, 60 });
  dc.box({ 2, 49, 78, 58 });
  dc.present_lock(false);
}

// a small box at another place every time
void draw_saver(guard_type& guard, unsigned time)
{
  vic::dc dc(guard);
  dc.present_lock();
  dc.cls();
  dc.set_color(vic::color::white);
  dc.box({ static_cast<std::int16_t>((time * 23U) % 116U), static_cast<std::int16_t>((time * 11U) % 52U),
           static_cast<std::int16_t>((time * 23U) % 116U + 8U), static_cast<std::int16_t>((time * 11U) % 52U + 8U) });
  dc.present_lock(false);
}

void on_stage(guard_type& guard, guard_type::stage_type stage, void*)
{
  if (stage == guard_type::stage_normal) { draw_screen(guard); }
  if (stage == guard_type::stage_dim)    { draw_saver(guard, 0U); }
}

bool touched();       // your input

int main()
{
  static vic::head::SSD1306<128, 64> oled(reinterpret_cast<vic::io::handle_type>(0x3C));
  guard_type::config_type config;
  config.off_after = 1200U;                 // off after 20 minutes
  static guard_type guard(oled, config);
  guard.init();
  guard.set_stage_handler(on_stage);
  draw_screen(guard);

  for (unsigned second = 1U; ; ++second) {
    vic::io::delay(1000U);
    guard.step();
    if (touched()) {
      guard.wake();
    }
    if ((guard.stage() == guard_type::stage_dim) && (second % 60U == 0U)) {
      draw_saver(guard, second / 60U);
    }
  }
}
```

## Showing the wear map

The third page of the demo uses cells of one pixel. An application would rather take cells of 8 x 8 pixels, for a service page
for example:

```cpp
typedef vic::head::burnin_guard<128, 64, 2, 2, 8> guard_type;     // 512 bytes for the wear map

// a gray box per cell, white = most worn
void draw_wear(vic::dc& dc, const guard_type& guard)
{
  const std::uint32_t max = guard.wear_max() / 255U + 1U;
  for (std::uint16_t row = 0U; row < guard_type::wear_rows(); ++row) {
    for (std::uint16_t column = 0U; column < guard_type::wear_columns(); ++column) {
      const std::uint8_t level = static_cast<std::uint8_t>(guard.wear(column, row) / max);
      dc.set_color(vic::color::argb(level, level, level));
      dc.box({ static_cast<std::int16_t>(column * 7), static_cast<std::int16_t>(row * 7),
               static_cast<std::int16_t>(column * 7 + 6), static_cast<std::int16_t>(row * 7 + 6) });
    }
  }
}
```
