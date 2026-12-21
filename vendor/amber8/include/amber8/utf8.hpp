#pragma once
#include "symbols.hpp"
#include <algorithm>
#include <iterator>
#include <string_view>

namespace amber8::font {
inline char32_t decode(std::string_view& s) {
    if (s.empty()) return 0;
    unsigned char first = s.front();
    s.remove_prefix(1);
    if (first < 128) return first;
    if (first < 0xc2 || first > 0xf4) return 0xfffd;
    int n = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
    char32_t code = first & (63 >> n);
    for (int i=0; i<n; ++i) {
        if (s.empty() || (s.front() & 0xc0) != 0x80) return 0xfffd;
        code = (code << 6) | (s.front() & 63);
        s.remove_prefix(1);
    }
    if ((n==2 && code<0x800) || (n==3 && code<0x10000) ||
        (code>=0xd800 && code<=0xdfff) || code>0x10ffff) return 0xfffd;
    return code;
}
inline const Symbol* lookup(char32_t code) {
    auto it = std::lower_bound(std::begin(symbols),std::end(symbols),code,
        [](const Symbol& s,char32_t value){ return s.code<value; });
    return it!=std::end(symbols) && it->code==code ? it : nullptr;
}
inline bool selector(char32_t c) { return c==0xfe0e || c==0xfe0f; }
}
