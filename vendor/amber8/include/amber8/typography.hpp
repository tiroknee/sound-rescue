#pragma once
#include "bold.hpp"
#include "utf8.hpp"

namespace amber8 {
enum class TextWrap { None, Word, Character };
enum class TextOverflow { Clip, Ellipsis };

struct TextStyle {
    Scale scale{1};
    Paint color = Shade{7};
    font::Weight weight = font::Weight::Regular;
    Opacity opacity{1};
    Spacing spacing{1};
    LineSpacing lineSpacing{0};
    HorizontalAlign horizontal = HorizontalAlign::Left;
    VerticalAlign vertical = VerticalAlign::Top;
    TextWrap wrap = TextWrap::None;
    TextOverflow overflow = TextOverflow::Clip;
};

namespace font::detail {
using Wide = std::int64_t;

// Keep the built-in bitmap font's cell rules here, outside line breaking.
struct Glyph {
    const Symbol* symbol;
    char ascii;
    int drop;

    explicit Glyph(char32_t code)
        : symbol(code < 128 ? nullptr : lookup(code)),
          ascii(code >= 32 && code <= 126 ? char(code) : '?'),
          drop(std::string_view("gjpqy,;").find(ascii) != std::string_view::npos) {}

    int columns() const { return symbol ? symbol->width : 5; }
    int rows() const { return symbol ? symbol->height : 7+drop; }
    int advance(const TextStyle& style) const {
        int gap = symbol && symbol->width==6 ? 0 : style.spacing.value();
        return (columns()+gap)*style.scale.value();
    }
    bool heavy(const TextStyle& style) const {
        return style.weight==Weight::Bold && columns()==5 && rows()<=8;
    }
    Letter letter() const {
        Letter g;
        if (symbol) std::copy_n(font::rows+symbol->offset, symbol->height, g.rows);
        else {
            auto bits = glyph[chars.find(ascii)];
            for (int r=0;r<7;++r) g.rows[r+drop]=std::uint8_t(bits>>((6-r)*8));
        }
        return g;
    }
    Size extent(const TextStyle& style) const {
        int z = style.scale.value();
        Size result{columns()*z, rows()*z};
        if (heavy(style) && z>1) {
            // Only strokes on the outer edges can extend the nominal box.
            // Descenders expand upward within the eighth row's existing bounds.
            auto g = letter();
            if (style.spacing.value()) {
                for (auto row : g.rows) if (row & 1) {
                    result.width += horizontalBands(z).extension();
                    break;
                }
            }
            if (rows()==7 && g.rows[6]) result.height += verticalBands(z).extension();
        }
        return result;
    }
};

struct Metrics {
    Wide width = 0, advance = 0;
    int height = 0;
    void append(char32_t code, const TextStyle& style) {
        if (selector(code)) return;
        Glyph g(code);
        auto extent = g.extent(style);
        width = std::max(width, advance+extent.width);
        height = std::max(height, extent.height);
        advance += g.advance(style);
    }
};

struct Line {
    std::string_view body;
    Metrics metrics;
    bool dots = false;
};

// Greedy scan with a single saved word boundary. The cursor owns no text.
struct Lines {
    std::string_view rest;
    bool done;

    explicit Lines(std::string_view text) : rest(text), done(text.empty()) {}

    void consumeBreak() {
        if (rest.empty() || (rest.front()!='\r' && rest.front()!='\n')) return;
        bool cr = rest.front()=='\r';
        rest.remove_prefix(1);
        if (cr && !rest.empty() && rest.front()=='\n') rest.remove_prefix(1);
    }

    Line next(Wide limit, const TextStyle& style) {
        const auto start = rest;
        Metrics m;
        m.height = 7*style.scale.value();
        Line word{};
        bool inGap = false;
        while (!rest.empty()) {
            auto before = rest;
            auto code = decode(rest);
            if (code=='\n' || code=='\r') {
                rest = before;
                consumeBreak();
                return {start.substr(0,start.size()-before.size()),m};
            }
            if (style.wrap==TextWrap::Word && code==' ' && !inGap && m.width)
                word = {start.substr(0,start.size()-before.size()),m};
            inGap = code==' ';
            auto after = m;
            after.append(code,style);
            if (style.wrap!=TextWrap::None && after.width>limit) {
                if (!word.body.empty()) {
                    rest = start.substr(word.body.size());
                    while (!rest.empty() && rest.front()==' ') rest.remove_prefix(1);
                    done = rest.empty();
                    consumeBreak();
                    return word;
                }
                // Force one complete glyph on a line narrower than that glyph.
                if (!m.width) {
                    m = after;
                    while (!rest.empty()) {
                        auto probe = rest;
                        if (!selector(decode(probe))) break;
                        rest = probe;
                    }
                } else rest = before;
                if (!rest.empty() && rest.front()!='\n' && rest.front()!='\r')
                    return {start.substr(0,start.size()-rest.size()),m};
                continue;
            }
            m = after;
        }
        done = true;
        return {start,m};
    }
};

inline Line ellipsize(std::string_view body, Wide limit, const TextStyle& style) {
    Metrics prefix, suffix;
    for (int i=0;i<3;++i) suffix.append('.',style);
    Line result{};
    auto rest = body;
    for (;;) {
        Metrics m{prefix.advance+suffix.width, prefix.advance+suffix.advance,
                  std::max(prefix.height,suffix.height)};
        if (m.width>limit) break;
        result = {body.substr(0,body.size()-rest.size()),m,true};
        if (rest.empty()) break;
        prefix.append(decode(rest),style);
    }
    return result;
}

template<class Emit>
Size layout(std::string_view text, Size box, const TextStyle& style, Emit emit) {
    if (box.empty() || text.empty()) return {};
    Lines lines(text);
    Wide y = 0, width = 0;
    auto line = lines.next(box.width,style);
    for (;;) {
        bool last = lines.done;
        Line following{};
        Wide nextY = y + line.metrics.height + style.lineSpacing.value();
        if (!last) following = lines.next(box.width,style);
        bool truncate = !last && nextY+following.metrics.height > box.height;
        if (style.overflow==TextOverflow::Ellipsis) {
            if (truncate || line.metrics.width>box.width)
                line = ellipsize(line.body,box.width,style);
            last |= truncate;
        }
        emit(line,y);
        width = std::max(width,line.metrics.width);
        if (last || nextY>=box.height)
            return {int(std::min<Wide>(width,box.width)),
                    int(std::min<Wide>(y+line.metrics.height,box.height))};
        y = nextY;
        line = following;
    }
}
}

namespace font {
inline Size measure(std::string_view text, Size bounds, const TextStyle& style = {}) {
    return detail::layout(text,bounds,style,[](const auto&,auto){});
}
inline Size measure(std::string_view text, const TextStyle& style = {}) {
    return measure(text,Size{INT32_MAX,INT32_MAX},style);
}
inline int width(std::string_view text, const TextStyle& style = {}) {
    return measure(text,style).width;
}
inline int height(std::string_view text, const TextStyle& style = {}) {
    return measure(text,style).height;
}
inline std::string_view fit(std::string_view text, int available, const TextStyle& style = {}) {
    detail::Metrics metrics;
    auto rest = text;
    while (!rest.empty()) {
        auto before = rest;
        auto code = decode(rest);
        if (code=='\n' || code=='\r') return text.substr(0,text.size()-before.size());
        metrics.append(code,style);
        if (metrics.width>available) return text.substr(0,text.size()-before.size());
    }
    return text;
}
}
}
