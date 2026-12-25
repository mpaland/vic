---
title: sdl
description: Emulates a display in an SDL window on Windows, Linux and macOS, with zoom, for developing and running the demos; only SDL3 is needed.
sidebar:
  order: 56
---

The `sdl` head emulates a graphic display in an SDL window on Windows, Linux (X11 and Wayland) and macOS. It takes
the same template and constructor parameters as the [`windows`](/vic/heads/windows/) and [`x11`](/vic/heads/x11/)
heads, so one emulation head covers every desktop: develop the application on the PC and run the vic demos. The only
dependency is SDL 3.2 or later (CMake: `find_package(SDL3)`, `SDL3::SDL3`). The head needs only `io::delay()` from
the I/O layer.

```cpp
#include "head/SDL.h"
```

## Template parameters and constructor

```cpp
template<std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y,
         std::uint16_t Viewport_Size_X = Screen_Size_X, std::uint16_t Viewport_Size_Y = Screen_Size_Y,
         std::uint16_t Density = 127U>
class sdl;

sdl(std::uint16_t viewport_x = 0U, std::uint16_t viewport_y = 0U,
    std::int16_t  window_x   = 0,  std::int16_t  window_y   = 0,
    std::uint8_t  zoom_x     = 1U, std::uint8_t  zoom_y     = 1U,
    const char*   caption    = "vic screen");
```

| Parameter | Type | Default | Meaning |
|---|---|---|---|
| `Screen_Size_X` | `std::uint16_t` | | screen (buffer) width |
| `Screen_Size_Y` | `std::uint16_t` | | screen (buffer) height |
| `Viewport_Size_X` | `std::uint16_t` | `Screen_Size_X` | viewport (window) width, at most the screen width |
| `Viewport_Size_Y` | `std::uint16_t` | `Screen_Size_Y` | viewport (window) height, at most the screen height |
| `Density` | `std::uint16_t` | 127 | pixels per inch of the panel, for the [layout](/vic/reference/layout/#density-and-fonts). 127: one layout unit (0.2 mm) is one pixel |
| `viewport_x` | `std::uint16_t` | 0 | viewport x position (left) on the screen |
| `viewport_y` | `std::uint16_t` | 0 | viewport y position (top) on the screen |
| `window_x` | `std::int16_t` | 0 | window x position on the desktop |
| `window_y` | `std::int16_t` | 0 | window y position on the desktop |
| `zoom_x` | `std::uint8_t` | 1 | x zoom factor |
| `zoom_y` | `std::uint8_t` | 1 | y zoom factor |
| `caption` | `const char*` | `"vic screen"` | window caption, must be valid until `init()` is called |

The head owns the window, it can't be copied. The frame buffer is a member array of `Screen_Size_X * Screen_Size_Y`
32 bit pixels (no heap), so make the head a static object.

## How it works

- `init()` initializes the SDL video subsystem (reference counted, several heads and a
  [`multihead`](/vic/heads/multihead/) of SDL heads work), creates a fixed size window (viewport size times zoom) at
  the given position, a renderer and a streaming texture of the viewport size with nearest neighbour scaling. If SDL
  fails (no display, no renderer) it prints the SDL error and the head stays inactive.
- The pixels are kept unzoomed in a 32 bit 0RGB frame buffer (`color::color_to_RGB888()`), `pixel_set()` writes one
  pixel. `pixel_get()` reads the frame buffer, so alpha blending and anti aliasing work. The zoom is done by the
  renderer when the texture is drawn into the window.
- `present()` services the SDL event queue, copies the viewport part of the frame buffer into the texture and
  presents it. `viewport_set()` scrolls the window over a larger screen. Closing the window (or Ctrl+C on the
  console) ends the program (`std::exit(0)`).
- `shutdown()` destroys the texture, the renderer and the window and quits the video subsystem.
- No orientation, the native hooks are the `drv` fallbacks.

## Input

`present()` empties the SDL event queue, so the application reads the keyboard and the mouse with an event watch,
which SDL calls for every event while `present()` polls the queue:

```cpp
bool SDLCALL on_event(void*, SDL_Event* ev)
{
  if ((ev->type == SDL_EVENT_KEY_DOWN) && (ev->key.key == SDLK_RETURN)) {
    // ...
  }
  return true;
}

SDL_AddEventWatch(on_event, nullptr);   // after head.init()
```

`demo/sdl/main.cpp` turns the mouse and the keyboard into the rotary knob of the
[focus demo](/vic/reference/widgets/#focus-and-buttons) this way: wheel down / up, Tab and the arrow keys turn it, the left or middle
button, Enter and Space press it (held for 500 ms is a long tap).

## The demo main.cpp

`demo/sdl/main.cpp` provides the head, the knob, the I/O layer and `main()` for the graphic demos
(`demo/demo_*.cpp`):

```cpp
#include "head/SDL.h"

// create a single head: 320 x 200 pixel window with zoom factor 2
vic::drv& get_singlehead()
{
  static vic::head::sdl<320, 200> _head( 0, 0, 0, 0, 2U, 2U );
  return _head;
}

// the only io function the emulation needs
void vic::io::delay(std::uint32_t time_to_delay)
{
  ::SDL_Delay(time_to_delay);
}

extern void demo(void);

int main()
{
  demo();
  vic::io::delay(100000U);
  return 0;
}
```

SDL3's `SDL.h` doesn't redefine `main()`, the program keeps its own. The demos are built with the SDL head on any
platform with `-DVIC_BUILD_DEMOS=ON -DVIC_DEMO_SDL=ON`, every demo is a target `vic_<demo>` linked with
`sdl/main.cpp` and `SDL3::SDL3`. SDL3 comes with the package manager (`sudo apt install libsdl3-dev`,
`brew install sdl3`, `vcpkg install sdl3`) or as the `SDL3-devel-<version>-VC.zip` release for Visual Studio; point
`CMAKE_PREFIX_PATH` to its `cmake` folder. On Windows the build copies `SDL3.dll` next to every demo. See
[Installation](/vic/getting-started/installation/).
