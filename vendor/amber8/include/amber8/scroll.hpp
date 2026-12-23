#pragma once
#include "menu.hpp"

namespace amber8 {
class ScrollView {
    Rect box_{};
    Size content_{};
    Point offset_{};
public:
    ScrollView(Rect box, Size content) { resize(box,content); }
    void resize(Rect box, Size content) {
        box_=box.empty() ? Rect{box.x,box.y,0,0} : box;
        content_=content.empty() ? Size{} : content;
        scrollTo(offset_);
    }
    Point offset() const { return offset_; }
    Rect bounds() const { return box_; }
    Size contentSize() const { return content_; }
    bool scrollTo(Point p) {
        Point next{std::clamp(p.x,0,std::max(0,content_.width-box_.width)),
                   std::clamp(p.y,0,std::max(0,content_.height-box_.height))};
        if (offset_.x==next.x && offset_.y==next.y) return false;
        offset_=next;
        return true;
    }
    bool scrollBy(Point delta) { return scrollTo(offset_.movedBy(delta.x,delta.y)); }
    CanvasView content(Surface& surface) const {
        return surface.region(box_).region({-offset_.x,-offset_.y,content_.width,content_.height});
    }
};

// All three extents use the same units (pixels or rows).
struct Scrollbar {
    std::size_t content, visible, offset;
    Rect thumb(Rect track) const {
        if (track.empty() || !visible || !content) return {};
        if (visible>=content) return track;
        int height=std::max(1,int(double(visible)/double(content)*track.height));
        int travel=track.height-height;
        auto limit=content-visible;
        int y=offset>=limit ? travel : int(double(offset)/double(limit)*travel);
        return {track.x,track.movedBy(0,y).y,track.width,height};
    }
    void draw(Widgets ui, Rect track) const {
        ui.canvas.rect(track,ui.style.track,ui.opacity);
        ui.canvas.rect(thumb(track),ui.style.accent,ui.opacity);
    }
};

struct ListProvider {
    virtual ~ListProvider() = default;
    virtual std::size_t size() const = 0;
    virtual std::string_view title(std::size_t index) const = 0;
};

class ListView {
    const ListProvider& provider_;
    Rect box_;
    std::size_t selected_=0, first_=0;
    detail::WidgetRows layout_{WidgetMetrics{}};

    std::size_t rows() const { return layout_.count(box_); }
    std::size_t sync() {
        auto count=provider_.size(), page=rows();
        selected_=count ? std::min(selected_,count-1) : 0;
        first_=std::min(first_,count>page ? count-page : 0);
        if (selected_<first_ || !page) first_=selected_;
        else if (selected_-first_>=page) first_=selected_-(page-1);
        return count;
    }
public:
    static constexpr std::size_t npos=std::string_view::npos;
    ListView(const ListProvider& provider, Rect box) : provider_(provider), box_(box) {}
    ListView(const ListProvider&&, Rect) = delete;
    // Input between paints uses the layout of the last drawn frame.
    void setMetrics(const WidgetMetrics& metrics) {
        layout_=detail::WidgetRows{metrics};
        sync();
    }
    void setBounds(Rect box) { box_=box; sync(); }
    std::size_t selected() { return sync() ? selected_ : npos; }
    std::size_t firstVisible() { sync(); return first_; }
    Scrollbar scrollbar() { auto count=sync(); return {count,rows(),first_}; }
    Action press(Key k) {
        auto count=sync();
        if (k==Key::escape) return Action::back;
        if (!count) return Action::none;
        auto old=selected_, last=count-1, page=std::max<std::size_t>(1,rows());
        switch (k) {
        case Key::enter: case Key::space: return Action::activate;
        case Key::home: selected_=0; break;
        case Key::end: selected_=last; break;
        case Key::up: if (selected_) --selected_; break;
        case Key::down: if (selected_<last) ++selected_; break;
        case Key::pageUp: selected_-=std::min(page,selected_); break;
        case Key::pageDown: selected_+=std::min(page,last-selected_); break;
        default: return Action::none;
        }
        sync();
        return old==selected_ ? Action::none : Action::moved;
    }
    Action handle(const Event& event) {
        if (auto k=std::get_if<KeyEvent>(&event))
            return k->action==KeyAction::Down ? press(k->key) : Action::none;
        if (auto w=std::get_if<WheelEvent>(&event)) {
            if (w->dy>0) return press(w->unit==WheelUnit::Pages ? Key::pageDown : Key::down);
            if (w->dy<0) return press(w->unit==WheelUnit::Pages ? Key::pageUp : Key::up);
        }
        if (auto p=std::get_if<PointerEvent>(&event)) {
            if (p->action!=PointerAction::Down || p->button!=Button::Primary) return Action::none;
            auto x=std::int64_t(p->position.x)-box_.x, y=std::int64_t(p->position.y)-box_.y;
            if (x<0 || x>=box_.width || y<0 || y>=box_.height || y%layout_.stride>=layout_.height) return Action::none;
            auto count=sync(), i=std::size_t(y/layout_.stride);
            if (i>=rows() || i>=count-first_ || first_+i==selected_) return Action::none;
            selected_=first_+i;
            return Action::moved;
        }
        return Action::none;
    }
    void draw(Widgets ui, bool focused=true) {
        layout_=detail::WidgetRows{ui.metrics};
        auto count=sync();
        auto view=ui.canvas.region(box_);
        if (view.clip_.empty() || !ui.opacity.value()) return;
        // Skip even nominally visible rows hidden by an ancestor CanvasView.
        const auto [height,stride]=layout_;
        auto top=view.clip_.y-view.oy_, bottom=top+view.clip_.height;
        auto end=std::min({rows(),count-first_,std::size_t((bottom+stride-1)/stride)});
        Widgets local{view,ui.style,ui.opacity,ui.metrics};
        for (auto i=std::size_t(top/stride);i<end;++i) {
            int y=int(i)*stride;
            if (std::int64_t(y)+height<=top) continue;
            auto index=first_+i;
            local.button({0,y,box_.width,height},provider_.title(index),focused && index==selected_);
        }
    }
};
}
