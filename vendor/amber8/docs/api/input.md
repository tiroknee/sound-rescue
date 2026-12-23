# Input events

Include `<amber8/input.hpp>` or the umbrella header. Hosts supply events. The application chooses the focused component, handles shortcuts and decides which events to forward. Map custom controls directly to [menu navigation](widgets.md) and pass other events to `handle()`.

`Event` is a C++17 variant with four alternatives. All positions are [logical canvas coordinates](layout.md#presentation). `Modifiers{shift, control, alt, meta}` holds four booleans, all false by default.

| Payload in field order | Meaning |
|---|---|
| `KeyEvent{key, action, modifiers, repeat}` | `KeyAction::Down` or `Up`. Defaults to `Key::unknown`, down, no modifiers and no repeat. Navigation keys retain their menu names. Letters, digits, modifiers and editing keys support shortcuts. |
| `TextEvent{text}` | Borrowed UTF-8 `std::string_view`. Use committed text from the host for insertions. Copy it before queueing beyond the source lifetime. |
| `PointerEvent{position, action, source, button, id, modifiers}` | `PointerAction::Down`, `Move`, `Drag`, `Up` or `Cancel`. Default is mouse move with `Button::None` and ID zero. Match source and ID for a gesture. Cancel ends a gesture without activation. Ignore the cancel position. |
| `WheelEvent{position, dx, dy, unit, modifiers}` | Fractional deltas, positive right and down. Defaults to zero motion and `WheelUnit::Steps`. Hosts can also report `Pixels` and `Pages`. |

`PointerSource` distinguishes Mouse, Touch and Pen. Buttons are None, Primary, Middle and Secondary. The SDL adapter uses Primary for touch, suppresses emulated duplicates and cancels a release outside the image. The browser keeps Tab navigation and page scrolling under DOM control. Host-specific shortcuts can still use the original platform event.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Menu<2> menu{std::array<Item,2>{{{"Radio"}, {"Settings"}}}};
    auto dispatch = [&](const Event& event) {
        if (auto k = std::get_if<KeyEvent>(&event); k && k->action == KeyAction::Down) {
            if (k->key == Key::j) return menu.next();
            if (k->key == Key::k) return menu.previous();
        }
        return menu.handle(event);
    };
    dispatch(KeyEvent{Key::j, KeyAction::Down});
    dispatch(KeyEvent{Key::down, KeyAction::Up});
    return menu.selected() == 1 ? 0 : 1;
}
```

See the SDL translator (source checkout) and the browser bridge (source checkout). These adapters stay outside the portable distribution. The showroom routes only events it uses. See [widgets](widgets.md) for editing, host clipboard operations and scrolling.
