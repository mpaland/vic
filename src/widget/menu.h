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
// \brief Menu widget, a menu tree with submenus, check, radio and value items, OK / Cancel pages, on a list
//
// Usage:
// static bool _beep = true;
// static std::int32_t _volume = 40;
// static const vic::widget::menu::value_type _vol = { &_volume, 0, 100, 5, 0U, " %", nullptr };
// static const vic::widget::menu::item_type _audio_items[] = {
//   { "Beep",   vic::widget::menu::ITEM_CHECK,  1U, &_beep },
//   { "Volume", vic::widget::menu::ITEM_VALUE,  2U, &_vol },
//   { "OK",     vic::widget::menu::ITEM_OK,     3U, nullptr },
//   { "Cancel", vic::widget::menu::ITEM_CANCEL, 4U, nullptr } };
// static const vic::widget::menu::node_type _audio = { "Audio", _audio_items, 4U };
// static const vic::widget::menu::item_type _root_items[] = {
//   { "Audio", vic::widget::menu::ITEM_SUB,    0U, &_audio },
//   { "Info",  vic::widget::menu::ITEM_ACTION, 5U, nullptr } };
// static const vic::widget::menu::node_type _root = { "Settings", _root_items, 2U };
//
// vic::widget::menu::config_type _cfg = { { { 0, 0, 128, 64 }, &_font, 0U, 3U, vic::color::white, vic::color::black,
//                                           vic::color::black, vic::color::white, vic::color::none }, true };
// vic::widget::menu mnu(_head, _cfg);
// mnu.init();
// mnu.set_root(_root);
// mnu.set_event_handler(on_menu, nullptr);   // on_menu() reads mnu.get_item()->id
//
// Tree:
// - the tree is const: nodes and items can be static const (in flash), nothing is created at runtime, the
//   items point to the variables of the application (bool, std::int32_t, char buffers) and to descriptors
// - item_type::ref by type: ITEM_SUB the child node_type, ITEM_CHECK a bool, ITEM_RADIO a radio_type,
//   ITEM_VALUE a value_type, ITEM_TEXT a zero terminated text (shown as value), else nullptr
//
// Behavior (ENTER = tap / short press, long ENTER = long tap / long press):
// - ITEM_ACTION, ITEM_TEXT: the handler gets event_tap (a text item opens the editor of the application)
// - ITEM_SUB opens the child node, ITEM_BACK goes up one level, the changes stay
// - ITEM_CHECK toggles the bool, ITEM_RADIO sets its var to its option, the handler gets event_tap
// - ITEM_VALUE enters the edit mode: NEXT / PREV step the value up / down (wrapping around, so NEXT alone
//   reaches every value), ENTER accepts (handler: event_tap), long ENTER cancels and restores the value
//   (handler: event_long_tap), touch: a tap on the left / right half of the row steps down / up, a tap on
//   another row accepts
// - ITEM_OK accepts the page: the handler gets event_tap, then the menu goes up one level
// - ITEM_CANCEL cancels the page: the check, radio and value variables of the page get the values they
//   had when the page was opened, the handler gets event_long_tap, then the menu goes up one level
// - long ENTER on a page cancels it if it has an ITEM_CANCEL, else it goes up one level
// - the handler reads get_item() and get_node(), refresh() redraws the items whose variables the application
//   changed, the menu redraws only the changed rows after its own changes
// - the menu is operated by NEXT and ENTER alone (see base::focus()), its list takes the focus
// - place() gives the menu a new rect: the title row keeps its height at the top, the list gets the rest.
//   show(false) hides the menu with its list
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_MENU_H_
#define _VIC_WIDGET_MENU_H_

#include "widget.h"
#include "list.h"


// maximum depth of the menu tree
#ifndef VIC_WIDGET_MENU_DEPTH
#define VIC_WIDGET_MENU_DEPTH  8U
#endif

// maximum number of check, radio and value variables kept for the cancel of the open OK / Cancel pages
#ifndef VIC_WIDGET_MENU_UNDO
#define VIC_WIDGET_MENU_UNDO   16U
#endif


namespace vic {
namespace widget {


class menu : public base
{
public:
  // item types
  enum : std::uint8_t {
    ITEM_ACTION = 0U,   // reported to the handler
    ITEM_SUB    = 1U,   // opens the child node (ref)
    ITEM_BACK   = 2U,   // goes up one level
    ITEM_OK     = 3U,   // accepts the page and goes up
    ITEM_CANCEL = 4U,   // restores the variables of the page and goes up
    ITEM_CHECK  = 5U,   // toggles a bool (ref)
    ITEM_RADIO  = 6U,   // sets a var to an option (ref: radio_type)
    ITEM_VALUE  = 7U,   // edits a value (ref: value_type)
    ITEM_TEXT   = 8U    // shows a text (ref) and is reported to the handler
  };

  // an item
  typedef struct tag_item_type {
    const char*   text;     // caption
    std::uint8_t  type;     // ITEM_ constant
    std::uint16_t id;       // application id
    const void*   ref;      // by type: ITEM_SUB node_type*, ITEM_CHECK bool*, ITEM_RADIO radio_type*,
                            // ITEM_VALUE value_type*, ITEM_TEXT const char*, else nullptr
  } item_type;

  // a node (page) of the tree
  typedef struct tag_node_type {
    const char*       title;    // title, shown with config.title
    const item_type*  items;    // items
    std::uint16_t     count;    // number of items
  } node_type;

  // a value
  typedef struct tag_value_type {
    std::int32_t*       var;        // the variable
    std::int32_t        min;        // lower end
    std::int32_t        max;        // upper end
    std::int32_t        step;       // step
    std::uint8_t        decimals;   // decimals of the shown value, e.g. 1 shows 215 as 21.5
    const char*         unit;       // unit appended to the value, e.g. " %", nullptr for none
    const char* const*  labels;     // nullptr for a number, else labels[var - min] is shown (a choice)
  } value_type;

  // a radio item: sets var to option
  typedef struct tag_radio_type {
    std::int32_t*  var;       // the variable
    std::int32_t   option;    // the value of this item
  } radio_type;

  // configuration
  typedef struct tag_config_type {
    list::config_type list_cfg; // list, the rect includes the title row
    bool              title;    // show the title of the node in the top row
  } config_type;

private:
  // a level of the open path
  typedef struct tag_level_type {
    const node_type*  node;         // node
    std::uint16_t     sel;          // selected item
    std::uint8_t      undo_base;    // first undo value of the node
  } level_type;

  dc                dc_;          // drawing context
  tc                tc_;          // text context
  config_type       config_;      // configuration
  list              list_;        // the list
  const node_type*  node_;        // the open node
  std::uint16_t     item_;        // the item of the last report
  std::uint8_t      depth_;       // number of levels above the open node
  std::uint8_t      undo_base_;   // first undo value of the open node
  std::uint8_t      undo_n_;      // number of undo values
  std::int32_t      edit_start_;  // value at the start of the edit mode
  level_type        stack_[VIC_WIDGET_MENU_DEPTH];
  std::int32_t      undo_[VIC_WIDGET_MENU_UNDO];
  char              buf_[32];     // shown value


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  menu(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , tc_(dc_)
    , config_(config)
    , list_(head, list_config(config))
    , node_(nullptr)
    , item_(0U)
    , depth_(0U)
    , undo_base_(0U)
    , undo_n_(0U)
    , edit_start_(0)
  {
    list_.set_event_handler(on_list, this);
  }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    draw_title();
    list_.init();
  }


  /**
   * Set the root node and show it
   * \param root Root node, must stay valid
   */
  void set_root(const node_type& root)
  {
    depth_  = 0U;
    undo_n_ = 0U;
    open(root);
  }


  /**
   * Returns the open node
   */
  inline const node_type* get_node() const
  {
    return node_;
  }


  /**
   * Returns the item of the last report to the handler (the selected item outside the handler)
   */
  inline const item_type* get_item() const
  {
    return !!node_ && (item_ < node_->count) ? &node_->items[item_] : nullptr;
  }


  /**
   * Go up one level, the changes of the page stay
   */
  void back()
  {
    if (depth_ == 0U) {
      return;
    }
    list_.set_edit(false);
    --depth_;
    undo_n_    = undo_base_;
    node_      = stack_[depth_].node;
    undo_base_ = stack_[depth_].undo_base;
    draw_title();
    list_.set_source(node_->count, row_cb, this);
    list_.set_selected(stack_[depth_].sel);
    item_ = stack_[depth_].sel;
  }


  /**
   * Redraw the items whose variables the application changed
   */
  inline void refresh()
  {
    list_.refresh();
  }


  /**
   * Enable or disable the events and the focus of the menu, e.g. while a page of the application covers it
   * \param enable True to enable
   */
  void event_enable(bool enable = true)
  {
    base::event_enable(enable);
    list_.event_enable(enable);
  }


  /**
   * Show or hide the menu with its list, see base::show()
   * \param on False to hide the menu
   */
  void show(bool on = true)
  {
    base::show(on);
    list_.show(on);
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * The title row keeps its height at the top of the place, the list gets the rest
   * \param rect The new place of the widget
   */
  void place(const rect_type& rect)
  {
    rect_type r = rect;
    if (r.right < r.left) {
      r.right = r.left;
    }
    if (r.bottom < r.top) {
      r.bottom = r.top;
    }
    config_.list_cfg.rect = r;
    // the list: below the title row, no list in a place which is lower than the title row
    r.top = static_cast<std::int16_t>(r.top + title_height(config_));
    if (r.top > r.bottom) {
      r.top = r.bottom;
    }
    list_.place(r);
  }


  /**
   * Redraw the menu
   */
  void redraw()
  {
    draw_title();
    list_.redraw();
  }


  /**
   * Returns the list of the menu, e.g. to give it the focus or to select an item
   */
  inline list& get_list()
  {
    return list_;
  }


protected:

  virtual bool is_inside(vertex_type vertex) const final
  {
    (void)vertex;
    return false;     // the list gets the events
  }


private:

  // height of the title row
  static inline std::int16_t title_height(const config_type& config)
  {
    if (!config.title) {
      return 0;
    }
    return static_cast<std::int16_t>(config.list_cfg.line_height != 0U ? config.list_cfg.line_height
                                     : (!!config.list_cfg.font ? config.list_cfg.font->info().ysize + 2U : 10U));
  }


  // the list config: below the title row
  static list::config_type list_config(const config_type& config)
  {
    list::config_type c = config.list_cfg;
    c.rect.top = static_cast<std::int16_t>(c.rect.top + title_height(config));
    return c;
  }


  // draw the title row
  void draw_title()
  {
    const std::int16_t th = title_height(config_);
    if ((th == 0) || !config_.list_cfg.font || !visible()) {
      return;
    }
    // the title row, cut at the bottom of a rect which is lower than the row
    rect_type r = { config_.list_cfg.rect.left, config_.list_cfg.rect.top, config_.list_cfg.rect.right, static_cast<std::int16_t>(config_.list_cfg.rect.top + th) };
    if (r.bottom > config_.list_cfg.rect.bottom) {
      r.bottom = config_.list_cfg.rect.bottom;
    }
    shader::clipping clip(r);
    dc_.present_lock();
    dc_.shader_register(&clip);
    dc_.set_color(config_.list_cfg.color_sel_bg);
    dc_.box(r);
    if (!!node_ && !!node_->title) {
      tc_.set_font(*config_.list_cfg.font);
      tc_.set_color(config_.list_cfg.color_sel_text);
      tc_.out({ static_cast<std::int16_t>(r.left + 3), static_cast<std::int16_t>(r.top + (th - static_cast<std::int16_t>(config_.list_cfg.font->info().ysize)) / 2) },
              reinterpret_cast<const std::uint8_t*>(node_->title));
    }
    dc_.shader_remove(&clip);
    dc_.present_lock(false);
  }


  // open a node: keep the variables of an OK / Cancel page for its cancel, show it
  void open(const node_type& node)
  {
    node_      = &node;
    undo_base_ = undo_n_;
    if (has_cancel()) {
      for_vars(true);
    }
    item_ = 0U;
    draw_title();
    list_.set_source(node_->count, row_cb, this);
  }


  // open the child node of an item
  void open_sub(const node_type& sub)
  {
    if (depth_ >= VIC_WIDGET_MENU_DEPTH) {
      return;
    }
    stack_[depth_].node      = node_;
    stack_[depth_].sel       = list_.get_selected();
    stack_[depth_].undo_base = undo_base_;
    ++depth_;
    open(sub);
  }


  // true if the open node has a cancel item
  bool has_cancel() const
  {
    for (std::uint16_t i = 0U; i < node_->count; ++i) {
      if (node_->items[i].type == ITEM_CANCEL) {
        return true;
      }
    }
    return false;
  }


  // save (true) or restore (false) the check, radio and value variables of the open node
  void for_vars(bool save)
  {
    std::uint8_t n = undo_base_;
    for (std::uint16_t i = 0U; (i < node_->count) && (n < VIC_WIDGET_MENU_UNDO); ++i) {
      const item_type& it = node_->items[i];
      std::int32_t* var = nullptr;
      bool* flag = nullptr;
      switch (it.type) {
        case ITEM_CHECK : flag = static_cast<bool*>(const_cast<void*>(it.ref)); break;
        case ITEM_RADIO : var  = static_cast<const radio_type*>(it.ref)->var;   break;
        case ITEM_VALUE : var  = static_cast<const value_type*>(it.ref)->var;   break;
        default : continue;
      }
      if (save) {
        undo_[n] = !!flag ? (*flag ? 1 : 0) : *var;
      }
      else if (!!flag) {
        *flag = undo_[n] != 0;
      }
      else {
        *var = undo_[n];
      }
      ++n;
    }
    if (save) {
      undo_n_ = n;
    }
  }


  // the source of the list rows
  static void row_cb(std::uint16_t index, list::row_type& row, void* arg)
  {
    menu& m = *static_cast<menu*>(arg);
    const item_type& it = m.node_->items[index];
    row.text = it.text;
    switch (it.type) {
      case ITEM_SUB :
        row.value = ">";
        break;
      case ITEM_CHECK :
        row.mark = *static_cast<const bool*>(it.ref) ? list::MARK_CHECK_ON : list::MARK_CHECK_OFF;
        break;
      case ITEM_RADIO : {
        const radio_type& r = *static_cast<const radio_type*>(it.ref);
        row.mark = (*r.var == r.option) ? list::MARK_RADIO_ON : list::MARK_RADIO_OFF;
        break;
      }
      case ITEM_VALUE :
        row.value = m.format(*static_cast<const value_type*>(it.ref));
        break;
      case ITEM_TEXT :
        row.value = static_cast<const char*>(it.ref);
        break;
      default :
        break;
    }
  }


  // format a value into buf_
  const char* format(const value_type& v)
  {
    const std::int32_t x = *v.var;
    if (!!v.labels) {
      return ((x >= v.min) && (x <= v.max)) ? v.labels[x - v.min] : "";
    }
    std::size_t n = 0U;
    std::uint32_t u = x < 0 ? 0U - static_cast<std::uint32_t>(x) : static_cast<std::uint32_t>(x);
    char d[12];
    std::size_t k = 0U;
    do {
      d[k++] = static_cast<char>('0' + u % 10U);
      u /= 10U;
    } while ((u != 0U) || (k <= v.decimals));
    if (x < 0) {
      buf_[n++] = '-';
    }
    while (k > 0U) {
      buf_[n++] = d[--k];
      if ((k == v.decimals) && (k > 0U)) {
        buf_[n++] = '.';
      }
    }
    for (const char* p = v.unit; !!p && (*p != 0) && (n < sizeof(buf_) - 1U); ++p) {
      buf_[n++] = *p;
    }
    buf_[n] = 0;
    return buf_;
  }


  // step the value of the edited item, wraps around
  void step(bool up)
  {
    const value_type& v = *static_cast<const value_type*>(node_->items[list_.get_selected()].ref);
    std::int32_t x = *v.var;
    if (up) {
      x = (x >= v.max) ? v.min : ((x + v.step > v.max) ? v.max : x + v.step);
    }
    else {
      x = (x <= v.min) ? v.max : ((x - v.step < v.min) ? v.min : x - v.step);
    }
    *v.var = x;
    list_.refresh();
  }


  // report the selected item to the handler
  void report(event_type ev)
  {
    item_ = list_.get_selected();
    notify(ev);
  }


  // ENTER on the selected item
  void activate()
  {
    const std::uint16_t i = list_.get_selected();
    if (i >= node_->count) {
      return;
    }
    const item_type& it = node_->items[i];
    switch (it.type) {
      case ITEM_SUB :
        if (!!it.ref) {
          open_sub(*static_cast<const node_type*>(it.ref));
        }
        break;
      case ITEM_BACK :
        back();
        break;
      case ITEM_OK :
        report(event_tap);
        back();
        break;
      case ITEM_CANCEL :
        for_vars(false);
        report(event_long_tap);
        back();
        break;
      case ITEM_CHECK : {
        bool& b = *static_cast<bool*>(const_cast<void*>(it.ref));
        b = !b;
        list_.refresh();
        report(event_tap);
        break;
      }
      case ITEM_RADIO : {
        const radio_type& r = *static_cast<const radio_type*>(it.ref);
        *r.var = r.option;
        list_.refresh();
        report(event_tap);
        break;
      }
      case ITEM_VALUE :
        edit_start_ = *static_cast<const value_type*>(it.ref)->var;
        list_.set_edit(true);
        break;
      default :   // ITEM_ACTION, ITEM_TEXT
        report(event_tap);
        break;
    }
  }


  // long ENTER: cancel the page if it has a cancel item, else go up
  void escape()
  {
    if (has_cancel() && (depth_ > 0U)) {
      for_vars(false);
      item_ = list_.get_selected();
      for (std::uint16_t i = 0U; i < node_->count; ++i) {
        if (node_->items[i].type == ITEM_CANCEL) {
          item_ = i;
        }
      }
      notify(event_long_tap);
    }
    back();
  }


  // accept / cancel the edited value
  void end_edit(bool accept)
  {
    if (!accept) {
      *static_cast<const value_type*>(node_->items[list_.get_selected()].ref)->var = edit_start_;
    }
    list_.set_edit(false);
    list_.refresh();
    report(accept ? event_tap : event_long_tap);
  }


  // the events of the list
  static void on_list(base& w, vertex_type v, event_type ev, void* arg)
  {
    (void)w;
    menu& m = *static_cast<menu*>(arg);
    if (!m.node_) {
      return;
    }
    const bool touch = v.x >= 0;
    if (m.list_.is_edit()) {
      switch (ev) {
        case event_next : m.step(true);  break;
        case event_prev : m.step(false); break;
        case event_long_tap : m.end_edit(false); break;
        case event_tap :
          if (touch && (m.list_.row_at(v) == m.list_.get_selected())) {
            // a tap on the edited row steps, left half down, right half up
            m.step(v.x >= (m.config_.list_cfg.rect.left + m.config_.list_cfg.rect.right) / 2);
          }
          else {
            m.end_edit(true);
          }
          break;
        default : break;
      }
      return;
    }
    if (touch && (m.list_.row_at(v) == list::NONE)) {
      return;     // a tap beside the rows
    }
    if (ev == event_tap) {
      m.activate();
    }
    else if (ev == event_long_tap) {
      m.escape();
    }
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_MENU_H_
