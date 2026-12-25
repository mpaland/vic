///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT)
//
// This file is part of the vic library.
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
// \brief main() for SDL demo programs (Windows, Linux, macOS)
// Link this file together with the according demo_xxx.cpp file
//
///////////////////////////////////////////////////////////////////////////////

#include "head/SDL.h"
#include "widget/widget.h"


// the size of the demo window: 320 x 200 pixels with zoom factor 2. A demo which needs another window sets these
// defines in CMakeLists.txt
#ifndef VIC_DEMO_WIDTH
#define VIC_DEMO_WIDTH    320
#define VIC_DEMO_HEIGHT   200
#define VIC_DEMO_ZOOM     2U
#endif

// create a single head
vic::drv& get_singlehead()
{
  static vic::head::sdl<VIC_DEMO_WIDTH, VIC_DEMO_HEIGHT> _head( 0, 0, 0, 0, VIC_DEMO_ZOOM, VIC_DEMO_ZOOM );
  return _head;
}


///////////////////////////////////////////////////////////////////////////////
// R O T A R Y   K N O B  -  the mouse and the keyboard of the head window as a knob with a push button
//
// wheel down / up                     -> event_next / event_prev (turn right / left)
// left or middle button, Enter, Space -> event_down, then event_up and event_tap (event_long_tap if held >= 500 ms)
// Tab, Down, Right / Up, Left         -> event_next / event_prev

namespace {

const Uint64 KNOB_LONG_MS = 500U;

vic::widget::event_type   knob_queue[32];
std::size_t               knob_head    = 0U, knob_tail = 0U;
bool                      knob_watch   = false;
Uint64                    knob_down_ms = 0U;
bool                      knob_down    = false;
float                     knob_wheel   = 0.0f;

void knob_push(vic::widget::event_type ev)
{
  const std::size_t next = (knob_head + 1U) % (sizeof(knob_queue) / sizeof(knob_queue[0]));
  if (next != knob_tail) {
    knob_queue[knob_head] = ev;
    knob_head = next;
  }
}

void knob_press(bool down)
{
  if (down && !knob_down) {
    knob_down    = true;
    knob_down_ms = ::SDL_GetTicks();
    knob_push(vic::widget::event_down);
  }
  else if (!down && knob_down) {
    knob_down = false;
    knob_push(vic::widget::event_up);
    knob_push((::SDL_GetTicks() - knob_down_ms >= KNOB_LONG_MS) ? vic::widget::event_long_tap : vic::widget::event_tap);
  }
}

// event watch, called by SDL_PollEvent() in present() of the head
bool SDLCALL knob_event(void*, SDL_Event* ev)
{
  switch (ev->type) {
    case SDL_EVENT_MOUSE_WHEEL :
      knob_wheel += (ev->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) ? -ev->wheel.y : ev->wheel.y;
      while (knob_wheel <= -1.0f) { knob_wheel += 1.0f; knob_push(vic::widget::event_next); }
      while (knob_wheel >=  1.0f) { knob_wheel -= 1.0f; knob_push(vic::widget::event_prev); }
      break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN :
    case SDL_EVENT_MOUSE_BUTTON_UP :
      if ((ev->button.button == SDL_BUTTON_LEFT) || (ev->button.button == SDL_BUTTON_MIDDLE)) {
        knob_press(ev->button.down);
      }
      break;
    case SDL_EVENT_KEY_DOWN :
    case SDL_EVENT_KEY_UP :
      if ((ev->key.key == SDLK_RETURN) || (ev->key.key == SDLK_SPACE)) {
        if (!ev->key.repeat) {
          knob_press(ev->key.down);
        }
      }
      else if (ev->key.down) {
        if ((ev->key.key == SDLK_TAB) || (ev->key.key == SDLK_DOWN) || (ev->key.key == SDLK_RIGHT)) { knob_push(vic::widget::event_next); }
        if ((ev->key.key == SDLK_UP) || (ev->key.key == SDLK_LEFT))                               { knob_push(vic::widget::event_prev); }
      }
      break;
    default :
      break;
  }
  return true;
}

} // namespace


/**
 * Get the next event of the rotary knob of the single head window
 * \param ev The event: event_next, event_prev, event_down, event_up, event_tap or event_long_tap
 * \return True if there was an event
 */
bool get_knob(vic::widget::event_type& ev)
{
  if (!knob_watch) {
    if (!::SDL_WasInit(SDL_INIT_VIDEO)) {
      return false;     // the head is not initialized yet
    }
    knob_watch = ::SDL_AddEventWatch(knob_event, nullptr);
  }
  if (knob_tail == knob_head) {
    return false;
  }
  ev        = knob_queue[knob_tail];
  knob_tail = (knob_tail + 1U) % (sizeof(knob_queue) / sizeof(knob_queue[0]));
  return true;
}


/**
 * Returns true while the knob button is held
 */
bool get_knob_pressed()
{
  return knob_down;
}


///////////////////////////////////////////////////////////////////////////////
// I / O   A B S T R A C T I O N

void vic::io::delay(std::uint32_t time_to_delay)
{
  ::SDL_Delay(time_to_delay);
}

///////////////////////////////////////////////////////////////////////////////


// demo
extern void demo(void);

// main
int main()
{
  // run the demo
  demo();

  // sleep
  vic::io::delay(100000U);

  return 0;
}
