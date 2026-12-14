---
title: LVGL
description: LVGL adapter, any vic head is the display of the LVGL GUI framework, one blit() per rendered area.
sidebar:
  order: 10
---

[LVGL](https://lvgl.io) is a GUI framework with windows, themes and many controls. The `lvgl` adapter makes any vic
head its display: LVGL renders into its own buffer, the flush hands every rendered area to the head with one `blit()`,
and the last area of a refresh ends with `present()`. LVGL's `XRGB8888` pixel is vic's `color::value_type`
(`0xAARRGGBB`), so no pixel is converted. Every head works, a memory mapped display, a
[`framebuffer`](/vic/heads/framebuffer/) in front of a serial display, a [`multihead`](/vic/heads/multihead/) or the
PC heads.

```cpp
#include "gui/lvgl.h"
```

The folder above `lvgl/` has to be on the include path (`"lvgl/lvgl.h"`), vic itself never needs LVGL.

## Constructor

```cpp
lvgl(drv& head, void* buffer, std::uint32_t buffer_size);
```

| Parameter | Type | Meaning |
|---|---|---|
| `head` | `drv&` | the head LVGL draws on, the LVGL display gets its size |
| `buffer` | `void*` | render buffer for `XRGB8888` pixels (4 byte per pixel), aligned to 4 byte, valid while the adapter lives |
| `buffer_size` | `std::uint32_t` | size of the render buffer in bytes, at least one screen line |

The constructor creates the LVGL display (`lv_display_create()`) in partial render mode, the destructor deletes it.
The adapter can't be copied, LVGL keeps its address.

| Function | Meaning |
|---|---|
| `display()` | the LVGL display, e.g. for `lv_indev_set_display()` |
| `context()` | the drawing context of the flush, a shader registered here (zoom, offset, ...) works on every LVGL pixel |

## Rules

- `lv_init()` is called before the adapter is created, and every LVGL call (`lv_timer_handler()` too) comes from one
  thread.
- A tenth of the screen is a good size for the render buffer. LVGL renders the changed areas in pieces of the buffer
  size, each piece is one `blit()`.
- LVGL's tick (`lv_tick_set_cb()`) and its input devices belong to the application: vic has no clock and no input.
- Little endian CPUs: LVGL stores `XRGB8888` as the bytes blue, green, red, X, which is vic's color word only in little
  endian order.
- `LV_COLOR_FORMAT_DEFAULT` in `lv_conf.h` can stay at its default, the adapter sets the format of its display.

## Example

```cpp
#include "head/Windows.h"
#include "gui/lvgl.h"

static std::uint32_t my_tick()                         // the application's millisecond clock
{
  return static_cast<std::uint32_t>(GetTickCount());
}

void gui_main()
{
  static vic::head::windows<480, 272> head(0U, 0U, 0U, 0U, 2U, 2U);   // zoom 2
  static std::uint32_t buf[480U * 27U];                 // render buffer, a tenth of the screen
  head.init();

  lv_init();
  lv_tick_set_cb(my_tick);
  vic::gui::lvgl gui(head, buf, sizeof(buf));           // LVGL draws on the head

  lv_obj_t* label = lv_label_create(lv_screen_active());
  lv_label_set_text(label, "Hello LVGL on vic");
  lv_obj_center(label);

  for (;;) {
    Sleep(lv_timer_handler());                          // LVGL says when it wants to run again
  }
}
```

## Test

The adapter's test (`test/test_gui_lvgl.cpp`) renders LVGL screens on the [`memory`](/vic/heads/memory/) head and
checks the pixels, the blits and the presents. It is built only with an LVGL checkout:

```
cmake -S . -B build -DVIC_LVGL_DIR=<path>/lvgl
```
