#pragma once
#include "widgets.hpp"
#include "input.hpp"
#include <array>

namespace amber8 {
enum class Action { none, moved, activate, back };
struct Item {
    std::string_view title;
    bool enabled = true;
};

template<std::size_t N>
class Menu {
    std::array<Item, N> items_;
    std::size_t focus_ = N;

    Action seek(std::size_t i, bool reverse) {
        for (std::size_t j = 0; j < N; ++j) {
            if (items_[i].enabled) {
                if (i == focus_) break;
                focus_ = i;
                return Action::moved;
            }
            i = step(i, reverse);
        }
        return Action::none;
    }

    static std::size_t step(std::size_t i, bool reverse) {
        if (reverse) return i == 0 ? N-1 : i-1;
        return i+1 == N ? 0 : i+1;
    }
public:
    explicit Menu(std::array<Item, N> items) : items_(items) { seek(0, false); }
    std::size_t selected() const { return focus_; }

    Action next() { return focus_ == N ? Action::none : seek(step(focus_, false), false); }
    Action previous() { return focus_ == N ? Action::none : seek(step(focus_, true), true); }
    Action first() { return focus_ == N ? Action::none : seek(0, false); }
    Action last() { return focus_ == N ? Action::none : seek(N-1, true); }

    Action press(Key k) {
        if (k == Key::escape) return Action::back;
        if (focus_ == N) return Action::none;
        switch (k) {
        case Key::enter: case Key::space: return Action::activate;
        case Key::home: return first();
        case Key::end: return last();
        case Key::left: case Key::up: case Key::backTab: return previous();
        case Key::right: case Key::down: case Key::tab: return next();
        default: return Action::none;
        }
    }

    Action handle(const Event& event) {
        auto key=std::get_if<KeyEvent>(&event);
        return key && key->action==KeyAction::Down ? press(key->key) : Action::none;
    }

    void row(Widgets ui, Point at, int gap = 12) const {
        for (std::size_t i = 0; i < N; ++i) {
            auto size=ui.buttonSize(items_[i].title);
            ui.button({at.x,at.y,size.width,size.height},items_[i].title,i==focus_,items_[i].enabled);
            at.x = detail::coordinate(std::int64_t(at.x)+size.width+gap);
        }
    }

    void list(Widgets ui, Rect box) const {
        if (box.empty()) return;
        detail::WidgetRows layout{ui.metrics};
        auto rows=layout.count(box);
        auto start = focus_ < N && focus_ >= rows ? focus_ - rows + 1 : 0;
        auto view=ui.canvas.region(box);
        Widgets local{view,ui.style,ui.opacity,ui.metrics};
        for (auto i=start; i<N && i-start<rows; ++i)
            local.button({0,int(i-start)*layout.stride,box.width,layout.height},items_[i].title,i==focus_,items_[i].enabled);
    }
};
}
