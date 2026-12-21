#pragma once
#include "geometry.hpp"
#include <string_view>
#include <variant>

namespace amber8 {
// Keep the original menu navigation values in order.
enum class Key {
    left, right, up, down, tab, backTab, home, end, enter, space, escape,
    backspace, deleteKey, pageUp, pageDown, insert,
    a,b,c,d,e,f,g,h,i,j,k,l,m,n,o,p,q,r,s,t,u,v,w,x,y,z,
    digit0,digit1,digit2,digit3,digit4,digit5,digit6,digit7,digit8,digit9,
    shift, control, alt, meta, unknown
};
struct Modifiers {
    bool shift=false, control=false, alt=false, meta=false;
};
enum class KeyAction { Down, Up };
struct KeyEvent {
    Key key=Key::unknown;
    KeyAction action=KeyAction::Down;
    Modifiers modifiers{};
    bool repeat=false;
};
// Borrowed UTF-8, valid for the duration of dispatch.
struct TextEvent { std::string_view text; };

enum class PointerSource { Mouse, Touch, Pen };
enum class PointerAction { Down, Move, Drag, Up, Cancel };
enum class Button { None, Primary, Middle, Secondary };
struct PointerEvent {
    Point position;
    PointerAction action=PointerAction::Move;
    PointerSource source=PointerSource::Mouse;
    Button button=Button::None;
    std::uint64_t id=0;
    Modifiers modifiers{};
};
enum class WheelUnit { Steps, Pixels, Pages };
struct WheelEvent {
    Point position;
    double dx=0, dy=0;
    WheelUnit unit=WheelUnit::Steps;
    Modifiers modifiers{};
};
using Event = std::variant<KeyEvent, TextEvent, PointerEvent, WheelEvent>;
}
