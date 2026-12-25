---
title: menu
description: A menu with submenus, check, radio and value items and OK / Cancel pages, from a const tree, operated by touch or by NEXT and ENTER.
sidebar:
  order: 12.7
---

`menu` is the logic of a menu on top of a [list](/vic/reference/widgets/list/). It shows a tree of nodes (pages)
with items:
- Submenus.
- Check, radio and value items, which change variables of the application.
- Back, OK and Cancel items.

The whole tree can be `static const`, in flash. Nothing is created at runtime: the items point to the variables of the
application and to small descriptors. The menu is operated by touch or by NEXT and ENTER alone, e.g. with two buttons
or a rotary knob (see [focus and buttons](/vic/reference/widgets/#focus-and-buttons)). It works on monochrome displays.

## Header

```cpp
#include "widget/menu.h"
```

## Example

![menu example](/vic/widgets/menu.png)

```cpp
#include "widget/menu.h"
#include "font/LCD_6x8.h"

typedef vic::widget::menu menu_type;
static vic::font::LCD_6x8 font;

// the variables of the application (RAM)
static bool          beep   = true;
static std::int32_t  volume = 40;
static std::int32_t  lang   = 0;
static char          name[13] = "VIC";

enum : std::uint16_t { ID_BEEP = 1U, ID_VOL, ID_AUDIO_OK, ID_AUDIO_CANCEL, ID_LANG, ID_NAME, ID_INFO };

// the tree (flash)
static const char* const LANGS[] = { "English", "Deutsch" };
static const menu_type::value_type VOLUME = { &volume, 0, 100, 5, 0U, " %", nullptr };
static const menu_type::value_type LANG   = { &lang, 0, 1, 1, 0U, nullptr, LANGS };
static const menu_type::item_type audio_items[] = {
  { "Beep",   menu_type::ITEM_CHECK,  ID_BEEP,         &beep },
  { "Volume", menu_type::ITEM_VALUE,  ID_VOL,          &VOLUME },
  { "OK",     menu_type::ITEM_OK,     ID_AUDIO_OK,     nullptr },
  { "Cancel", menu_type::ITEM_CANCEL, ID_AUDIO_CANCEL, nullptr }
};
static const menu_type::node_type audio = { "Audio", audio_items, 4U };
static const menu_type::item_type root_items[] = {
  { "Audio",    menu_type::ITEM_SUB,    0U,      &audio },
  { "Language", menu_type::ITEM_VALUE,  ID_LANG, &LANG },
  { "Name",     menu_type::ITEM_TEXT,   ID_NAME, name },
  { "Info",     menu_type::ITEM_ACTION, ID_INFO, nullptr }
};
static const menu_type::node_type root = { "Settings", root_items, 4U };

// a 128 x 64 monochrome display: a title row and 5 rows
menu_type::config_type cfg = { { { 0, 0, 128, 64 }, &font, 0U, 3U,
                                 vic::color::white, vic::color::black, vic::color::black, vic::color::white,
                                 vic::color::none }, true };
menu_type mnu(_head, cfg);

void on_menu(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)v; (void)ev; (void)arg;
  const menu_type::item_type* it = static_cast<menu_type&>(w).get_item();
  switch (it->id) {
    case ID_AUDIO_OK : /* save the settings */ break;    // event_tap
    case ID_NAME :     /* show an editor page */ break;
    default : break;
  }
}

mnu.init();
mnu.set_root(root);
mnu.set_event_handler(on_menu, nullptr);
vic::widget::base::focus(vic::widget::event_next);     // the menu takes the focus
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `list_cfg` | `list::config_type` | Configuration of the [list](/vic/reference/widgets/list/#configuration), its rect includes the title row |
| `title` | `bool` | Show the title of the open node in the top row (in the sel colors) |

`VIC_WIDGET_MENU_DEPTH` (default 8) is the maximum depth of the tree. `VIC_WIDGET_MENU_UNDO` (default 16) is the
number of variables kept for the Cancel of the open OK / Cancel pages (32 bit each). Define them before the include
to change them.

## Tree

```cpp
typedef struct tag_item_type {
  const char*   text;     // caption
  std::uint8_t  type;     // ITEM_ constant
  std::uint16_t id;       // application id
  const void*   ref;      // by type, see below
} item_type;

typedef struct tag_node_type {
  const char*       title;    // title, shown with config.title
  const item_type*  items;    // items
  std::uint16_t     count;    // number of items
} node_type;

typedef struct tag_value_type {
  std::int32_t*       var;        // the variable
  std::int32_t        min, max;   // range
  std::int32_t        step;       // step
  std::uint8_t        decimals;   // decimals of the shown value, e.g. 1 shows 215 as 21.5
  const char*         unit;       // appended to the value, e.g. " %", nullptr for none
  const char* const*  labels;     // nullptr for a number, else labels[var - min] is shown (a choice)
} value_type;

typedef struct tag_radio_type {
  std::int32_t*  var;       // the variable
  std::int32_t   option;    // the value of this item
} radio_type;
```

| Type | `ref` | Shown | ENTER | Handler |
|---|---|---|---|---|
| `ITEM_ACTION` | `nullptr` | Text | Reported | `event_tap` |
| `ITEM_SUB` | `const node_type*` | Text and `>` | Opens the child node | – |
| `ITEM_BACK` | `nullptr` | Text | Goes up one level, the changes stay | – |
| `ITEM_OK` | `nullptr` | Text | Accepts the page and goes up | `event_tap` |
| `ITEM_CANCEL` | `nullptr` | Text | Restores the page and goes up | `event_long_tap` |
| `ITEM_CHECK` | `bool*` | Check box, right aligned | Toggles the bool | `event_tap` |
| `ITEM_RADIO` | `const radio_type*` | Radio circle, right aligned | Sets `*var = option`, the other radios of the var follow | `event_tap` |
| `ITEM_VALUE` | `const value_type*` | Value or label and unit, right aligned | Edit mode | `event_tap` / `event_long_tap` |
| `ITEM_TEXT` | `const char*` | Text, right aligned | Reported, e.g. to open an editor page | `event_tap` |

## Operation

| | NEXT (knob right) | PREV (knob left) | ENTER (press) | Long ENTER (long press) |
|---|---|---|---|---|
| Navigation | Next item | Previous item | By item type (table above) | Cancel the page if it has an `ITEM_CANCEL`, else go up |
| Value edit mode | + step, wraps from max to min | − step, wraps from min to max | Accept | Cancel, the value is restored |

The wrap around lets NEXT alone reach every value. With touch, a tap is ENTER and a long tap is long ENTER. In value
edit mode, a tap on the left / right half of the edited row steps down / up. A tap on another row accepts the value.

### OK and Cancel

A page with an `ITEM_CANCEL` is a form: when it opens, the menu keeps the values of its check, radio and value
variables. Changes to them take effect at once.
- **OK** keeps the changes. The handler gets `event_tap`, e.g. to save the settings.
- **Cancel**, or a long ENTER anywhere on the page, restores the kept values. The handler gets `event_long_tap`.

A page without Cancel is left with an `ITEM_BACK` item or a long ENTER, and the changes stay. Going up restores the
selection of the upper page.

### Texts

An `ITEM_TEXT` shows a text buffer of the application. ENTER reports it, and the application shows an editor page
over the menu: an [editfield](/vic/reference/widgets/editfield/), a [keyboard](/vic/reference/widgets/keyboard/) and
an [editor](/vic/reference/widgets/editor/). Meanwhile `event_enable(false)` keeps the covered menu from events and
the focus. After the editor accepted or cancelled, the application closes the page, enables the menu, gives it the
focus and calls `redraw()`. The focus demo does this for a name and a PIN.

## Member functions

### Constructor

```cpp
menu(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration params |

### init

```cpp
virtual void init() final;
```

Draw the widget.

### set_root

```cpp
void set_root(const node_type& root);
```

Set the root node and show it. The node must stay valid.

### get_node / get_item

```cpp
const node_type* get_node() const;
const item_type* get_item() const;
```

Returns the open node and the item of the last report to the handler. Read them in the handler.

### back

```cpp
void back();
```

Go up one level, the changes of the page stay.

### refresh

```cpp
void refresh();
```

Redraw the items whose variables the application changed. Only the changed rows are drawn. The menu refreshes itself
after its own changes.

### event_enable

```cpp
void event_enable(bool enable = true);
```

Enable or disable events and focus of the menu, e.g. while a page of the application covers it.

### get_list

```cpp
list& get_list();
```

Returns the list of the menu, e.g. to read or set the selection.

### place

```cpp
void place(const rect_type& rect);
```

Give the menu its place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part. It sets the rect of the
configuration: the title row keeps its height at the top of the place, the list gets the rest and scrolls to keep
the selection visible. Row height, scrollbar width and font stay. Nothing is drawn, `init()` draws the menu there.

| Parameter | Description |
|---|---|
| `rect` | The new place of the menu, title row included |

### show

```cpp
void show(bool on = true);
```

Show or hide the menu together with its list, like `show()` of every widget.

### redraw

```cpp
void redraw();
```

Redraw the menu: title row and list.

## Events

The list of the menu gets the events and the focus. The menu handles them and reports to its handler as in the
tables above. See [input routing](/vic/reference/widgets/#input-routing).
