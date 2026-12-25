///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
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
// \brief Editor widget, glues a keyboard to an edit field: the keys edit the text, enter accepts, cancel restores
//
// Usage:
// vic::widget::editfield field(_head, _field_cfg);
// vic::widget::keyboard  kb(_head, _kb_cfg);
// vic::widget::editor::config_type _cfg = { &kb, &field };
// vic::widget::editor ed(_head, _cfg);
// field.init(); kb.init(); ed.init();
// ed.set_event_handler(on_edit, nullptr);     // event_tap: accepted, event_long_tap: cancelled
//
// Behavior:
// - the editor is the event handler of the keyboard and the edit field, set your handler on the editor
// - char keys insert at the cursor, backspace erases before it, a long tap on backspace clears the text,
//   the cursor keys move the cursor, a tap on the field places the cursor
// - an edit session starts with the constructor / set_field() and again after each end, the editor keeps
//   a copy of the text of the session start (no heap)
// - accept: enter (tap / short ENTER) or accept(), the text stays, the handler gets event_tap
// - cancel: the cancel key, a long tap / long ENTER on enter or cancel(), the text of the session start is
//   restored, the handler gets event_long_tap
// - with the focus (see base::focus()) the focus leaves the keyboard after enter and cancel
// - accept() and cancel() serve OK / Cancel buttons of a dialog
// - the editor draws nothing, it is not focusable and not hit by events
// - show(false) hides the editor: the keys and the taps on the field are ignored, the text and the cursor stay.
//   The editor has no place(), the keyboard and the edit field have their own
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_EDITOR_H_
#define _VIC_WIDGET_EDITOR_H_

#include "widget.h"
#include "editfield.h"
#include "keyboard.h"


namespace vic {
namespace widget {


class editor : public base
{
public:
  // configuration
  typedef struct tag_config_type {
    keyboard*   kb;       // keyboard, must stay valid
    editfield*  field;    // edit field, must stay valid, nullptr for none (see set_field())
  } config_type;

private:
  config_type config_;                              // configuration
  char        start_[VIC_WIDGET_EDITFIELD_LEN + 1U]; // text at the session start


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  editor(drv& head, const config_type& config)
    : base(head)
    , config_(config)
  {
    start_[0] = 0;
    if (!!config_.kb) {
      config_.kb->set_event_handler(on_key, this);
    }
    editfield* f = config_.field;
    config_.field = nullptr;
    set_field(f);
  }


  /**
   * dtor: release the keyboard and the edit field
   */
  ~editor()
  {
    if (!!config_.kb) {
      config_.kb->set_event_handler(nullptr);
    }
    if (!!config_.field) {
      config_.field->set_event_handler(nullptr);
    }
  }


  /**
   * Init: the editor draws nothing
   */
  virtual void init() final
  { }


  /**
   * Set the edit field the keys go to and start a new session, the cursor is shown only in the active field
   * \param field Edit field, nullptr for none
   */
  void set_field(editfield* field)
  {
    if (!!config_.field && (config_.field != field)) {
      config_.field->show_cursor(false);
      config_.field->set_event_handler(nullptr);
    }
    config_.field = field;
    if (!!field) {
      field->set_event_handler(on_field, this);
      field->show_cursor(true);
    }
    start();
  }


  /**
   * Returns the active edit field
   */
  inline editfield* get_field() const
  {
    return config_.field;
  }


  /**
   * Returns the last key of the keyboard, see keyboard::get_key()
   */
  inline std::uint16_t get_key() const
  {
    return !!config_.kb ? config_.kb->get_key() : static_cast<std::uint16_t>(keyboard::KEY_NONE);
  }


  /**
   * Accept the text: it becomes the start of the next session, the handler gets event_tap
   */
  void accept()
  {
    start();
    notify(event_tap);
  }


  /**
   * Cancel: restore the text of the session start, the handler gets event_long_tap
   */
  void cancel()
  {
    if (!!config_.field) {
      config_.field->set_text(start_);
    }
    notify(event_long_tap);
  }


protected:

  virtual bool is_inside(vertex_type vertex) const final
  {
    (void)vertex;
    return false;
  }


private:

  // start a session: copy the text
  void start()
  {
    std::size_t n = 0U;
    if (!!config_.field) {
      const char* t = config_.field->get_text();
      for (; t[n] != 0; ++n) {
        start_[n] = t[n];
      }
    }
    start_[n] = 0;
  }


  // a key of the keyboard
  static void on_key(base& w, vertex_type v, event_type ev, void* arg)
  {
    (void)w; (void)v;
    editor& ed = *static_cast<editor*>(arg);
    if (((ev != event_tap) && (ev != event_long_tap)) || !ed.visible()) {
      return;     // a hidden editor takes no key
    }
    const bool lng = ev == event_long_tap;
    editfield* f = ed.config_.field;
    const std::uint16_t key = ed.get_key();
    switch (key) {
      case keyboard::KEY_ENTER :
        if (lng) { ed.cancel(); } else { ed.accept(); }
        break;
      case keyboard::KEY_CANCEL :
        ed.cancel();
        break;
      case keyboard::KEY_BACKSPACE :
        if (!!f) {
          if (lng) { f->clear(); } else { f->erase(); }
        }
        break;
      case keyboard::KEY_LEFT :
        if (!!f && (f->get_cursor() > 0U)) {
          f->set_cursor(f->get_cursor() - 1U);
        }
        break;
      case keyboard::KEY_RIGHT :
        if (!!f) {
          f->set_cursor(f->get_cursor() + 1U);
        }
        break;
      default :
        if (!!f) {
          f->insert(key);   // control keys (shift, switch) are not inserted
        }
        break;
    }
  }


  // a touch on the edit field places the cursor
  static void on_field(base& w, vertex_type v, event_type ev, void* arg)
  {
    editor& ed = *static_cast<editor*>(arg);
    if (ed.visible() && (&w == ed.config_.field) && ((ev == event_down) || (ev == event_tap)) && (v.x >= 0)) {
      ed.config_.field->set_cursor(ed.config_.field->cursor_at(v));
    }
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_EDITOR_H_
