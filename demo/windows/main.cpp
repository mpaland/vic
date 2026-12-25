///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2020, PALANDesign Hannover, Germany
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
// \brief main() for Windows demo programs
// Link this file together with the according demo_xxx.cpp file
//
///////////////////////////////////////////////////////////////////////////////

#include <Windows.h>

#include "head/windows.h"
#include "head/multihead.h"
#include "widget/widget.h"


// the size of the demo window: 320 x 200 pixels with zoom factor 2. A demo which needs another window sets these
// defines in CMakeLists.txt
#ifndef VIC_DEMO_WIDTH
#define VIC_DEMO_WIDTH    320
#define VIC_DEMO_HEIGHT   200
#define VIC_DEMO_ZOOM     2U
#endif

// the single head
static vic::head::windows<VIC_DEMO_WIDTH, VIC_DEMO_HEIGHT>& singlehead()
{
  static vic::head::windows<VIC_DEMO_WIDTH, VIC_DEMO_HEIGHT> _head( 0, 0, 0, 0, VIC_DEMO_ZOOM, VIC_DEMO_ZOOM );
  return _head;
}


// create a single head
vic::drv& get_singlehead()
{
  return singlehead();
}


///////////////////////////////////////////////////////////////////////////////
// R O T A R Y   K N O B  -  the mouse and the keyboard of the single head window as a knob with a push button
//
// wheel down / up                   -> event_next / event_prev (turn right / left)
// left or middle button, Enter, Space -> event_down, then event_up and event_tap (event_long_tap if held >= 500 ms)
// Tab, Down, Right / Up, Left       -> event_next / event_prev

namespace {

const DWORD KNOB_LONG_MS = 500U;

CRITICAL_SECTION          knob_cs;
vic::widget::event_type   knob_queue[32];
std::size_t               knob_head = 0U, knob_tail = 0U;
WNDPROC                   knob_old_proc = nullptr;
DWORD                     knob_down_ms  = 0U;
bool                      knob_down     = false;
int                       knob_wheel    = 0;

void knob_push(vic::widget::event_type ev)
{
  ::EnterCriticalSection(&knob_cs);
  const std::size_t next = (knob_head + 1U) % (sizeof(knob_queue) / sizeof(knob_queue[0]));
  if (next != knob_tail) {
    knob_queue[knob_head] = ev;
    knob_head = next;
  }
  ::LeaveCriticalSection(&knob_cs);
}

void knob_press(bool down)
{
  if (down && !knob_down) {
    knob_down    = true;
    knob_down_ms = ::GetTickCount();
    knob_push(vic::widget::event_down);
  }
  else if (!down && knob_down) {
    knob_down = false;
    knob_push(vic::widget::event_up);
    knob_push((::GetTickCount() - knob_down_ms >= KNOB_LONG_MS) ? vic::widget::event_long_tap : vic::widget::event_tap);
  }
}

// runs on the window thread
LRESULT CALLBACK knob_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
  switch (msg) {
    case WM_MOUSEWHEEL :
      knob_wheel += GET_WHEEL_DELTA_WPARAM(wparam);
      while (knob_wheel <= -WHEEL_DELTA) { knob_wheel += WHEEL_DELTA; knob_push(vic::widget::event_next); }
      while (knob_wheel >=  WHEEL_DELTA) { knob_wheel -= WHEEL_DELTA; knob_push(vic::widget::event_prev); }
      return 0;
    case WM_LBUTTONDOWN :
    case WM_MBUTTONDOWN :
      knob_press(true);
      return 0;
    case WM_LBUTTONUP :
    case WM_MBUTTONUP :
      knob_press(false);
      return 0;
    case WM_KEYDOWN :
      if ((wparam == VK_RETURN) || (wparam == VK_SPACE)) {
        if (!(lparam & (1L << 30))) {     // no auto repeat
          knob_press(true);
        }
        return 0;
      }
      if ((wparam == VK_TAB) || (wparam == VK_DOWN) || (wparam == VK_RIGHT)) { knob_push(vic::widget::event_next); return 0; }
      if ((wparam == VK_UP) || (wparam == VK_LEFT))                         { knob_push(vic::widget::event_prev); return 0; }
      break;
    case WM_KEYUP :
      if ((wparam == VK_RETURN) || (wparam == VK_SPACE)) {
        knob_press(false);
        return 0;
      }
      break;
    default :
      break;
  }
  return ::CallWindowProcA(knob_old_proc, hwnd, msg, wparam, lparam);
}

} // namespace


/**
 * Get the next event of the rotary knob of the single head window
 * \param ev The event: event_next, event_prev, event_down, event_up, event_tap or event_long_tap
 * eturn True if there was an event
 */
bool get_knob(vic::widget::event_type& ev)
{
  if (!knob_old_proc) {
    HWND hwnd = singlehead().hwnd_;
    if (!hwnd) {
      return false;     // the head is not initialized yet
    }
    ::InitializeCriticalSection(&knob_cs);
    knob_old_proc = reinterpret_cast<WNDPROC>(::SetWindowLongPtrA(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(knob_proc)));
  }
  bool got = false;
  ::EnterCriticalSection(&knob_cs);
  if (knob_tail != knob_head) {
    ev        = knob_queue[knob_tail];
    knob_tail = (knob_tail + 1U) % (sizeof(knob_queue) / sizeof(knob_queue[0]));
    got       = true;
  }
  ::LeaveCriticalSection(&knob_cs);
  return got;
}


/**
 * Returns true while the knob button is held
 */
bool get_knob_pressed()
{
  return knob_down;
}


// create a two windows as multihead
template<std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y>
vic::drv& get_multihead()
{
  static vic::head::windows<250, 100> _head0( 0, 0, 0,   0, 4U, 4U );
  static vic::head::windows<250, 100> _head1( 0, 0, 0, 440, 4U, 4U );
  static vic::head::multihead<250U, 400U, 2U> _multihead = { { _head0, { 0, 0 }}, { _head1, { 0, 100 }} };
  return _multihead;
}


// create a text single head
vic::drv& get_text_singlehead()
{
  static vic::head::windows_text<16, 4> _head( 0, 0, 0, 0 );
  return _head;
}


// create a text multihead
vic::drv& get_text_multihead()
{
  static vic::head::windows_text<12, 4> _head0( 0, 0,   0, 0 );
  static vic::head::windows_text<12, 4> _head1( 0, 0, 450, 0 );
  static vic::head::multihead<24U, 4U, 2U> _multihead = { { _head0, { 0U, 0U }}, { _head1, { 12U, 0U }} };
  return _multihead;
}


///////////////////////////////////////////////////////////////////////////////
// I / O   A B S T R A C T I O N

void vic::io::delay(std::uint32_t time_to_delay)
{
  ::Sleep(time_to_delay);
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
