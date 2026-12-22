#pragma once
#include <SDL3/SDL.h>
#include <amber8/input.hpp>
#include <amber8/viewport.hpp>

namespace amber8::sdl {
inline std::optional<Key> translate(SDL_Keycode key, SDL_Keymod mods) {
    if (key>=SDLK_A && key<=SDLK_Z) return Key(int(Key::a)+int(key-SDLK_A));
    if (key>=SDLK_0 && key<=SDLK_9) return Key(int(Key::digit0)+int(key-SDLK_0));
    switch (key) {
    case SDLK_LEFT: return Key::left;
    case SDLK_RIGHT: return Key::right;
    case SDLK_UP: return Key::up;
    case SDLK_DOWN: return Key::down;
    case SDLK_TAB: return (mods & SDL_KMOD_SHIFT) ? Key::backTab : Key::tab;
    case SDLK_HOME: return Key::home;
    case SDLK_END: return Key::end;
    case SDLK_RETURN: case SDLK_KP_ENTER: return Key::enter;
    case SDLK_SPACE: return Key::space;
    case SDLK_ESCAPE: return Key::escape;
    case SDLK_BACKSPACE: return Key::backspace;
    case SDLK_DELETE: return Key::deleteKey;
    case SDLK_INSERT: return Key::insert;
    case SDLK_PAGEUP: return Key::pageUp;
    case SDLK_PAGEDOWN: return Key::pageDown;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return Key::shift;
    case SDLK_LCTRL: case SDLK_RCTRL: return Key::control;
    case SDLK_LALT: case SDLK_RALT: return Key::alt;
    case SDLK_LGUI: case SDLK_RGUI: return Key::meta;
    default: return {};
    }
}

inline Modifiers modifiers(SDL_Keymod m) {
    return {bool(m&SDL_KMOD_SHIFT),bool(m&SDL_KMOD_CTRL),bool(m&SDL_KMOD_ALT),bool(m&SDL_KMOD_GUI)};
}

inline Button button(Uint8 b) {
    switch (b) {
        case SDL_BUTTON_LEFT: return Button::Primary;
        case SDL_BUTTON_MIDDLE: return Button::Middle;
        case SDL_BUTTON_RIGHT: return Button::Secondary;
        default: return Button::None;
    }
}

// Mouse positions are in window units, fingers are normalized to the window.
inline std::optional<Event> input(const SDL_Event& e, Size logical, Size output,
                                  Size window, SDL_Keymod mods) {
    auto view=Viewport::fit(logical,output);
    auto map=[&](double x,double y) -> std::optional<Point> {
        if (window.empty()) return {};
        return view.map(x*output.width/window.width,y*output.height/window.height);
    };
    auto pointer=[&](std::optional<Point> p,PointerAction action,PointerSource source,
                     Button b,Uint64 id) -> std::optional<Event> {
        if (!p && action!=PointerAction::Up && action!=PointerAction::Cancel) return {};
        return PointerEvent{p.value_or(Point{}),p ? action : PointerAction::Cancel,
                            source,b,id,modifiers(mods)};
    };
    using A=PointerAction;
    switch (e.type) {
    case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP:
        return KeyEvent{translate(e.key.key,e.key.mod).value_or(Key::unknown),
                        e.type==SDL_EVENT_KEY_DOWN ? KeyAction::Down : KeyAction::Up,
                        modifiers(e.key.mod),e.key.repeat};
    case SDL_EVENT_TEXT_INPUT:
        if (e.text.text) return TextEvent{e.text.text};
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e.button.which==SDL_TOUCH_MOUSEID) break;
        return pointer(map(e.button.x,e.button.y),e.type==SDL_EVENT_MOUSE_BUTTON_DOWN ? A::Down : A::Up,
                       PointerSource::Mouse,button(e.button.button),e.button.which);
    case SDL_EVENT_MOUSE_MOTION: {
        if (e.motion.which==SDL_TOUCH_MOUSEID) break;
        auto state=e.motion.state;
        auto b=state&SDL_BUTTON_LMASK ? Button::Primary : state&SDL_BUTTON_RMASK ? Button::Secondary :
               state&SDL_BUTTON_MMASK ? Button::Middle : Button::None;
        return pointer(map(e.motion.x,e.motion.y),state ? A::Drag : A::Move,PointerSource::Mouse,b,e.motion.which);
    }
    case SDL_EVENT_FINGER_DOWN: case SDL_EVENT_FINGER_MOTION:
    case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED:
        if (e.tfinger.touchID==SDL_MOUSE_TOUCHID) break;
        return pointer(view.map(double(e.tfinger.x)*output.width,double(e.tfinger.y)*output.height),
                       e.type==SDL_EVENT_FINGER_DOWN ? A::Down : e.type==SDL_EVENT_FINGER_MOTION ? A::Drag :
                       e.type==SDL_EVENT_FINGER_UP ? A::Up : A::Cancel,
                       PointerSource::Touch,Button::Primary,e.tfinger.fingerID);
    case SDL_EVENT_MOUSE_WHEEL:
        if (auto p=map(e.wheel.mouse_x,e.wheel.mouse_y)) {
            int sign=e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED ? -1 : 1;
            return WheelEvent{*p,sign*e.wheel.x,-sign*e.wheel.y,WheelUnit::Steps,modifiers(mods)};
        }
        break;
    }
    return {};
}
}
