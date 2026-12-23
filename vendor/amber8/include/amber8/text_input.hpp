#pragma once
#include "widgets.hpp"
#include "input.hpp"
#include <cstring>
#include <functional>

namespace amber8 {
struct Clipboard {
    virtual ~Clipboard() = default;
    virtual std::string_view read() = 0;
    virtual bool write(std::string_view text) = 0;
};

struct TextInputOptions {
    std::size_t maxBytes=0, maxCharacters=0;  // Zero leaves this limit unset.
    bool (*filter)(char32_t)=nullptr;
    bool masked=false;
    std::uint32_t blinkMs=500;
    Scale scale{2};
};

class TextInput {
    char* data_;
    std::size_t limit_, length_=0, characters_=0, cursor_=0, anchor_=0;
    TextInputOptions options_;
    std::int64_t scroll_=0;

    static bool continuation(char c) { return (c&0xc0)==0x80; }
    std::size_t previous(std::size_t i) const {
        if (i) --i;
        while (i && continuation(data_[i])) --i;
        return i;
    }
    std::size_t next(std::size_t i) const {
        if (i<length_) ++i;
        while (i<length_ && continuation(data_[i])) ++i;
        return i;
    }
    bool space(std::size_t i) const {
        auto suffix=text().substr(i);
        auto c=font::decode(suffix);
        return c==' ' || c==0xa0 || (c>=0x2000 && c<=0x200a) || c==0x202f || c==0x3000;
    }
    std::size_t step(bool right, bool word) const {
        auto i=cursor_;
        if (!word) return right ? next(i) : previous(i);
        if (right) {
            while (i<length_ && !space(i)) i=next(i);
            while (i<length_ && space(i)) i=next(i);
        } else {
            while (i && space(previous(i))) i=previous(i);
            while (i && !space(previous(i))) i=previous(i);
        }
        return i;
    }
    static std::size_t count(std::string_view s) {
        return std::count_if(s.begin(),s.end(),[](char c){return !continuation(c);});
    }
    bool move(std::size_t pos, bool extend) {
        bool changed=pos!=cursor_ || (!extend && anchor_!=pos);
        cursor_=pos;
        if (!extend) anchor_=pos;
        return changed;
    }
    bool erase() {
        auto selected=selection();
        if (selected.empty()) return false;
        auto start=std::min(anchor_,cursor_), end=std::max(anchor_,cursor_);
        characters_-=count(selected);
        std::memmove(data_+start,data_+end,length_-end+1);
        length_-=selected.size();
        return move(start,false);
    }
    bool allowed(char32_t code, std::string_view bytes) const {
        if (code<32 || (code>=127 && code<=159) || code==0x2028 || code==0x2029) return false;
        if (code==0xfffd && bytes!="\xef\xbf\xbd") return false;
        return !options_.filter || options_.filter(code);
    }

    // Move the suffix once to the buffer end, only after accepting a replacement.
    // On construction the initial bytes are compacted forwards in place.
    bool insert(std::string_view source, bool initializing=false) {
        if (!limit_ || source.empty()) return false;
        if (!initializing) {
            std::less<const char*> less;
            if (less(source.data(),data_+limit_+1) && less(data_,source.data()+source.size())) return false;
        }
        auto start=std::min(anchor_,cursor_), end=std::max(anchor_,cursor_);
        auto suffix=length_-end, pos=start, chars=characters_-count(selection());
        while (!source.empty()) {
            auto before=source;
            auto code=font::decode(source);
            auto bytes=before.substr(0,before.size()-source.size());
            if (!allowed(code,bytes)) continue;
            if (bytes.size()>limit_-suffix-pos || (options_.maxCharacters && chars>=options_.maxCharacters)) break;
            if (pos==start && suffix) std::memmove(data_+limit_-suffix,data_+end,suffix);
            std::memmove(data_+pos,bytes.data(),bytes.size());
            pos+=bytes.size();
            ++chars;
        }
        if (pos==start) return false;
        if (suffix) std::memmove(data_+pos,data_+limit_-suffix,suffix);
        length_=pos+suffix;
        data_[length_]=0;
        characters_=chars;
        move(pos,false);
        return true;
    }
    int advance(char32_t c, const TextStyle& style) const {
        if (options_.masked) c='*';
        return font::selector(c) ? 0 : font::detail::Glyph(c).advance(style);
    }

public:
    TextInput(char* buffer, std::size_t capacity, TextInputOptions options={})
        : data_(buffer), limit_(buffer && capacity ? capacity-1 : 0), options_(options) {
        if (!buffer || !capacity) return;
        if (options.maxBytes) limit_=std::min(limit_,options.maxBytes);
        std::size_t n=0;
        while (n<limit_ && buffer[n]) ++n;
        insert({buffer,n},true);
        buffer[length_]=0;
    }
    TextInput(const TextInput&)=delete;
    TextInput& operator=(const TextInput&)=delete;
    std::string_view text() const { return length_ ? std::string_view{data_,length_} : std::string_view{}; }
    std::size_t cursor() const { return cursor_; }
    std::size_t characters() const { return characters_; }
    std::string_view selection() const {
        auto first=std::min(anchor_,cursor_);
        return text().substr(first,std::max(anchor_,cursor_)-first);
    }
    bool selectAll() {
        bool changed=anchor_!=0 || cursor_!=length_;
        anchor_=0;
        cursor_=length_;
        return changed;
    }
    bool handle(const Event& event, Clipboard* clipboard=nullptr) {
        if (auto input=std::get_if<TextEvent>(&event)) return insert(input->text);
        auto k=std::get_if<KeyEvent>(&event);
        if (!k || k->action!=KeyAction::Down) return false;
        bool shortcut=k->modifiers.control || k->modifiers.meta;
        bool word=shortcut || k->modifiers.alt, shift=k->modifiers.shift;
        if (shortcut) {
            if (k->key==Key::a) return selectAll();
            if (clipboard && k->key==Key::v) return insert(clipboard->read());
            if (clipboard && (k->key==Key::c || k->key==Key::x)) {
                if (options_.masked || selection().empty() || !clipboard->write(selection())) return false;
                return k->key==Key::x && erase();
            }
        }
        switch (k->key) {
        case Key::home: return move(0,shift);
        case Key::end: return move(length_,shift);
        case Key::left: case Key::right: {
            bool right=k->key==Key::right;
            if (!shift && !selection().empty())
                return move(right ? std::max(anchor_,cursor_) : std::min(anchor_,cursor_),false);
            return move(step(right,word),shift);
        }
        case Key::deleteKey: case Key::backspace:
            if (selection().empty()) anchor_=step(k->key==Key::deleteKey,word);
            return erase();
        default: return false;
        }
    }
    bool cursorVisible(std::uint64_t nowMs) const {
        return !options_.blinkMs || (nowMs/options_.blinkMs)%2==0;
    }
    std::int64_t scrollX() const { return scroll_; }
    void draw(Widgets ui, Rect box, std::uint64_t nowMs, bool focused=true) {
        if (box.empty()) return;
        auto view=ui.canvas.region(box);
        const auto& colors=ui.style;
        view.clear(colors.background,ui.opacity);
        TextStyle style{options_.scale,colors.foreground};
        style.opacity=ui.opacity;
        auto prefix=text().substr(0,cursor_);
        std::int64_t caret=0;
        while (!prefix.empty()) caret+=advance(font::decode(prefix),style);
        auto suffix=text().substr(cursor_);
        auto extent=caret;
        while (!suffix.empty() && extent<scroll_+box.width)
            extent+=advance(font::decode(suffix),style);
        auto left=std::max<std::int64_t>(0,caret-box.width+1);
        auto right=std::min(caret,std::max<std::int64_t>(0,extent-box.width+1));
        scroll_=std::clamp(scroll_,left,right);
        auto rest=text();
        auto x=-scroll_;
        auto first=std::min(cursor_,anchor_), last=std::max(cursor_,anchor_);
        while (!rest.empty() && x<box.width) {
            auto before=rest;
            auto pos=length_-before.size();
            int width=advance(font::decode(rest),style);
            if (width && x+width>0) {
                bool selected=focused && pos>=first && pos<last;
                if (selected) view.rect({int(x),0,width,box.height},colors.accent,ui.opacity);
                style.color=selected ? colors.background : colors.foreground;
                auto glyph=before.substr(0,before.size()-rest.size());
                view.text(options_.masked ? "*" : glyph,Point{int(x),0},style);
            }
            x+=width;
        }
        if (focused && cursorVisible(nowMs))
            view.rect({int(caret-scroll_),0,1,box.height},colors.accent,ui.opacity);
    }
};
}
