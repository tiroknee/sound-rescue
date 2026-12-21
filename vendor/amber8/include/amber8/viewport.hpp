#pragma once
#include "layout.hpp"
#include <optional>

namespace amber8 {
struct Viewport {
    Size logical;
    Rect bounds;

    static constexpr Viewport fit(Size logical, Size output) {
        if (logical.empty() || output.empty()) return {logical,{}};
        const int scale=std::min(output.width/logical.width,output.height/logical.height);
        Size scaled{logical.width*scale,logical.height*scale};
        if (!scale) {
            using Wide=std::int64_t;
            scaled.width=std::max<Wide>(1,std::min<Wide>(output.width,Wide(output.height)*logical.width/logical.height));
            scaled.height=std::max<Wide>(1,std::min<Wide>(output.height,Wide(output.width)*logical.height/logical.width));
        }
        return {logical,layout::align({0,0,output.width,output.height},scaled)};
    }

    // Test fractional positions before truncation so a point just outside stays outside.
    constexpr std::optional<Point> map(double x, double y) const {
        if (bounds.empty() || logical.empty()) return {};
        x-=bounds.x;
        y-=bounds.y;
        if (!(x>=0 && x<bounds.width && y>=0 && y<bounds.height)) return {};
        return Point{std::min(logical.width-1,int(x*logical.width/bounds.width)),
                     std::min(logical.height-1,int(y*logical.height/bounds.height))};
    }
};
}
