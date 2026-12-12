---
title: editor
description: Glues an on-screen keyboard to an edit field. The keys edit the text, enter accepts, cancel restores the text.
sidebar:
  order: 7.6
---

`editor` connects a [keyboard](/vic/reference/widgets/keyboard/) to an [editfield](/vic/reference/widgets/editfield/).
The keyboard is just a keyboard and the edit field just displays a text and a cursor. The editor holds the logic:
- It inserts the chars at the cursor and moves the cursor.
- It ends an edit session: enter accepts the text, cancel restores the text the session started with.

The editor draws nothing and is not focusable. It works the same with touch and with buttons (NEXT and ENTER, or a
rotary knob, see [focus and buttons](/vic/reference/widgets/#focus-and-buttons)).

![Keyboard demo](/vic/media/demo_keyboard.png)

## Header

```cpp
#include "widget/editor.h"
```

## Example

```cpp
#include "widget/editor.h"

vic::widget::editfield field(_head, field_cfg);
vic::widget::keyboard  kb(_head, kb_cfg);
vic::widget::editor::config_type cfg = { &kb, &field };
vic::widget::editor ed(_head, cfg);
field.init();
kb.init();
ed.set_event_handler(on_edit, nullptr);

void on_edit(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  if (ev == vic::widget::event_tap) {
    // accepted: field.get_text() is the new text
  }
  else if (ev == vic::widget::event_long_tap) {
    // cancelled: the field shows the text of the session start again
  }
}
```

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `kb` | `keyboard*` | Keyboard, must stay valid |
| `field` | `editfield*` | Edit field, must stay valid, `nullptr` for none (see `set_field()`) |

The editor becomes the event handler of the keyboard and of the edit field, set your handler on the editor. The
destructor releases both. The copy of the session text is a buffer of `VIC_WIDGET_EDITFIELD_LEN + 1` bytes inside the
editor, there is no heap.

## Keys

| Key | Tap / ENTER | Long tap / long ENTER |
|---|---|---|
| char | Insert at the cursor (upper case while shift is on) | Insert at the cursor |
| backspace | Erase the char before the cursor | Clear the text |
| ◀ / ▶ | Move the cursor left / right | Move the cursor left / right |
| ↵ enter | **Accept** | **Cancel** |
| ✕ cancel | **Cancel** | **Cancel** |
| shift, switch | Handled by the keyboard | Handled by the keyboard (caps lock) |

A tap on the edit field places the cursor.

## Ending an edit

An edit session starts with the constructor or `set_field()`, and again after each accept.

- **Accept:** ↵ (a tap or a short ENTER) or `accept()`. The text stays and becomes the start of the next session. The
  handler gets `event_tap`.
- **Cancel:** ✕, a long tap or long ENTER on ↵, or `cancel()`. The text of the session start is restored and the
  handler gets `event_long_tap`. The numeric, decimal and hex pads have no ✕ key, so a long ↵ cancels them.

With the focus, ↵ and ✕ pass the focus on to the next widget, because the entry is over. The application decides what
follows, e.g. it closes the page of the editor or gives the focus to the next field.

### OK and Cancel buttons

A dialog with OK and Cancel [buttons](/vic/reference/widgets/button/) next to the field calls `accept()` and
`cancel()` from their handlers. With the focus, NEXT reaches the buttons after the last key of the keyboard:

```cpp
void on_ok(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  if (ev == vic::widget::event_tap) {
    static_cast<vic::widget::editor*>(arg)->accept();
  }
}
ok.set_event_handler(on_ok, &ed);
```

## Member functions

### Constructor

```cpp
editor(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration params |

### init

```cpp
virtual void init() final;
```

Does nothing, the editor draws nothing. Init the keyboard and the edit field.

### set_field / get_field

```cpp
void set_field(editfield* field);
editfield* get_field() const;
```

Set the edit field the keys go to and start a new session. The cursor is shown only in the active field, so several
fields can share one keyboard: a tap on a field calls `set_field()` with it.

### get_key

```cpp
std::uint16_t get_key() const;
```

Returns the last key of the keyboard, see [`keyboard::get_key()`](/vic/reference/widgets/keyboard/#get_key).

### accept

```cpp
void accept();
```

Accept the text: it becomes the start of the next session, the handler gets `event_tap`.

### cancel

```cpp
void cancel();
```

Restore the text of the session start, the handler gets `event_long_tap`.

## Events

The editor is never hit by events (it has no area), it gets the events of its keyboard and edit field. Its handler
gets `event_tap` on accept and `event_long_tap` on cancel. See [input routing](/vic/reference/widgets/#input-routing).
