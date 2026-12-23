# Widgets and stateful components

Include `<amber8/amber8.hpp>` or the individual headers below. The application owns data, focus, routing and repaint scheduling. Pass a `Widgets` value to draw into a Canvas or CanvasView. A component can retain selection, scroll offset or cursor position between frames. No component reads a platform clock or clipboard directly.

## Drawing and fixed menus

`<amber8/widgets.hpp>` provides `Widgets{surface, style, opacity, metrics}`. The surface is borrowed. The style is copied by value. Omit it for defaults. Opacity defaults to one and applies to each drawing operation. Nested menus and lists inherit style, opacity and metrics. All three arguments after the surface are optional.

| WidgetStyle field | Default | Use |
|---|---|---|
| `background` | `0x000000` | Field background and focused button text |
| `foreground` | `0xffffff` | Labels and ordinary text |
| `accent` | `0x3399ff` | Focus, selection, filled meters and active switches |
| `muted` | `0x888888` | Disabled labels and inactive knobs |
| `track` | `0x333333` | Meter and scrollbar tracks |
| `normalOpacity` | `Opacity{0.9}` | Enabled button text without focus |
| `disabledOpacity` | `Opacity{0.55}` | Disabled button text |
| `buttonAlignment` | `HorizontalAlign::Center` | Left, center or right within the button |
| `weight` | `font::Weight::Regular` | Font weight for labels and buttons, including menu and list rows |

Two widget groups can use different styles on one surface. Read or change `ui.style.accent` directly. Assign `ui.style = next` to replace all five colors. Changing a style leaves existing pixels untouched. Have the application call `screen.invalidate()` and repaint when switching its theme.

### Sizing and measurement

`WidgetMetrics` uses logical pixels. Set `ui.metrics` once or modify individual fields. Drawing and measuring use the same settings.

| Field | Default | Use |
|---|---:|---|
| `textScale` | 2× | Labels and buttons, including menu and list text |
| `buttonHeight` | 26 | Automatic button height |
| `buttonPadding` | 13 | Added on each side when calculating button width |
| `rowGap` | 8 | Vertical space between menu or list buttons |
| `toggleWidth`, `toggleHeight` | 40, 18 | Point-based toggle dimensions |
| `togglePadding` | 2 | Inset for the square knob, reduced as needed to leave at least one pixel |

`buttonSize(title)` returns the measured text width plus both paddings and the configured height. `toggleSize()` returns the default switch size for this group. `rowHeight()` returns the distance between row origins, including the gap (34 by default). Dimensions must be positive and gaps and padding nonnegative. Invalid values assert in debug and clamp to these minima in release. Measurements saturate at INT32_MAX.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen{160,64};
    Widgets ui{screen};
    ui.metrics = {Scale{1},14,6,2,24,12,1};
    ui.style.weight = font::Weight::Bold;
    ui.style.normalOpacity = Opacity{1};
    auto size = ui.buttonSize("SETTINGS");
    ui.button({0,0,size.width,size.height}, "SETTINGS", false);
    ui.toggle(Point{0,ui.rowHeight()}, true);
    ui.toggle(Rect{40,16,60,24}, false);
    return ui.rowHeight()==16 && ui.toggleSize().width==24 ? 0 : 1;
}
```

| Method | Geometry and behavior |
|---|---|
| `label(Point, title[, Scale])` | Use the foreground color. An explicit scale overrides textScale. |
| `button(Rect, title, focused, enabled = true)` | Fit text to the full supplied rectangle. Focused text uses full group opacity. Normal and disabled text multiply their opacity by group opacity. Disabled buttons ignore focus. |
| `meter(Rect, percent)` | Clamp to 0–100 and fill horizontally. |
| `toggle(Point, on)` | Draw at the supplied origin using toggleSize(). |
| `toggle(Rect, on)` | Pass an explicit Rect to override dimensions. The two-coordinate form `toggle({x,y}, on)` still selects Point. |

`<amber8/menu.hpp>` provides `Menu<N>` constructed from `std::array<Item,N>`. Keep the title storage alive. `selected()` returns N if no item is enabled.

Use `next()` and `previous()` to wrap and skip disabled items. Use `first()` and `last()` to select the first or last enabled item. Each returns `Action::moved` when the selection changes and `Action::none` otherwise, including on empty and fully disabled menus.

`press(Key)` and `handle(const Event&)` return `Action::none`, `moved`, `activate` or `back`. Only key-down events trigger actions through `handle()`. Use `row(Widgets, Point, gap = 12)` for a command strip or `list(Widgets, Rect)` for a scrolling menu.

For migration, group x and y into a Point. Use a Rect with height 10 for legacy meters and 26 for buttons. For N positive rows, use height `ui.metrics.buttonHeight + (N-1)*ui.rowHeight()`. A shorter box clips the first button. See the receiver example (source checkout).

## Single-line editing

`<amber8/text_input.hpp>` provides `TextInput(char* buffer, size_t capacity, TextInputOptions options = {})`. Initialize the buffer with a C string or zeroes. Capacity includes the terminating zero. The editor normalizes the initial value in place, starts at the end and maintains the terminator when capacity is positive. Null or zero capacity disables insertion. Keep the buffer alive and use the editor exclusively to mutate it. Reconstruct the editor if the application replaces the contents.

| Option | Default | Meaning |
|---|---|---|
| `maxBytes` | 0 | Additional byte limit excluding the terminator. Zero leaves only the capacity limit. |
| `maxCharacters` | 0 | Maximum Unicode scalar values. Zero disables this limit. Combining marks count separately. |
| `filter` | null | Optional `bool(char32_t)` predicate. Return true to accept a character. |
| `masked` | false | Display one asterisk per character and block cut and copy. The application buffer still holds plaintext. |
| `blinkMs` | 500 | Milliseconds per visible or hidden interval. Zero keeps the cursor visible. |
| `scale` | 2 | Typed bitmap scale. |

`handle(const Event&, Clipboard* = nullptr)` returns whether the field or selection changed. Copy alone returns false. Route committed UTF-8 through [TextEvent](input.md). Initialization, typing and paste skip malformed sequences, control characters, line separators and filtered characters. They stop before the first accepted character that would exceed either limit. If nothing fits, the selection stays intact. Supply input storage separate from the editable buffer.

- Left and Right move by code point. Home and End jump to the line boundaries. Shift extends the selection. Backspace and Delete remove the selection or one adjacent character.
- Control, Meta or Alt with movement or deletion traverses whitespace-delimited words. Control or Meta with A, C, X or V selects all, copies, cuts or pastes.
- Implement `Clipboard::read()` to return a borrowed string view valid through dispatch. `write(std::string_view)` must consume the text immediately and return success. Failed writes preserve the selection. Hosts with asynchronous paste can deliver a TextEvent when the text arrives.

`text()` and `selection()` borrow the buffer until the next edit. `cursor()` returns a byte offset. `characters()` counts code points. `selectAll()` reports a changed selection. `draw(Widgets, Rect, nowMs, focused = true)` paints the field and adjusts `scrollX()` in pixels to expose the caret. Use `cursorVisible(nowMs)` with host time to schedule blink repaints. Pass false for focus to hide the caret and selection.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    char command[33]{};
    TextInput input{command, sizeof command, TextInputOptions{32, 12}};
    input.handle(TextEvent{"Café"});
    input.handle(KeyEvent{Key::left, KeyAction::Down, Modifiers{true}});
    input.handle(TextEvent{"e"});
    Canvas display{160,24};
    input.draw({display}, display.bounds(), 0);
    return input.text() == "Cafe" ? 0 : 1;
}
```

## Scrolling and large lists

`<amber8/scroll.hpp>` provides three components.

- `ScrollView(Rect box, Size content)` tracks a two-axis pixel offset. `resize(box, content)` reclamps it. `scrollTo(Point)` and `scrollBy(Point)` report whether it moved. Read `bounds()`, `contentSize()` and `offset()`. Draw in content coordinates through `content(Surface&)`, a clipped CanvasView. Reacquire it after scrolling or resizing.
- `ListView(const ListProvider&, Rect)` borrows a provider with `size() const` and `title(size_t) const`. Keep it alive and stable during each call. Titles must remain valid through rendering each row. `draw(Widgets, focused = true)` queries only visible titles. Drawing remembers the row height and gap for pointer hits, page navigation and scrollbar queries until the next draw. Call `list.setMetrics(ui.metrics)` before handling input or measuring a scrollbar ahead of the first draw or after resizing. Clicking a row gap does nothing. `selected()` returns `ListView::npos` when empty. `firstVisible()` returns the first row index, zero when empty. Changing the provider count or calling `setBounds(Rect)` clamps selection and scroll position on access.
- `ListView::press(Key)` handles Up, Down, Page Up, Page Down, Home, End, Enter, Space and Escape. Navigation stops at the ends. `handle(const Event&)` also accepts primary pointer presses and wheel events. A wheel event moves one row by direction or one page for page units. Route wheel input only to its intended list. Both calls return an Action.
- `Scrollbar{content, visible, offset}` uses one unit throughout, such as pixels or rows. `ListView::scrollbar()` returns a snapshot. `thumb(Rect track)` returns the vertical indicator bounds. Empty content or zero visibility yields no thumb. Content that fits fills the track. `draw(Widgets, Rect)` paints the track and thumb. The application handles scrolling.

```cpp
#include <amber8/amber8.hpp>

struct Channels final : amber8::ListProvider {
    std::size_t size() const override { return 1000000; }
    std::string_view title(std::size_t i) const override {
        return i % 2 ? "RELAY" : "LOCAL";
    }
};

int main() {
    using namespace amber8;
    Canvas display{160,94};
    Channels data;
    ListView list{data, {0,0,150,94}};
    list.press(Key::end);
    list.draw({display});
    list.scrollbar().draw({display}, {152,0,8,94});
    return list.firstVisible() == 999997 ? 0 : 1;
}
```
