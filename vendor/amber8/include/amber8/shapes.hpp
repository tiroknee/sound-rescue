#pragma once
#include "geometry.hpp"
#include <cmath>

namespace amber8::detail {
// Half-open runs in local coordinates. Keep derived endpoints wide until clipping.
using Axis = std::int64_t;
struct Span { Axis left, right; };

struct RoundedBox {
    Rect box;
    Axis radius;
    Axis top() const { return box.y; }
    Axis bottom() const { return top() + box.height; }
    Span row(Axis y) const {
        Axis d = std::min(y-top(), bottom()-1-y);
        Axis inset = 0;
        if (d < radius) {
            double dy = radius-d-0.5;
            inset = radius - Axis(std::sqrt(radius*radius-dy*dy)+0.5);
        }
        return {box.x+inset, Axis(box.x)+box.width-inset};
    }
};

struct Ellipse {
    Rect box;
    Axis top() const { return box.y; }
    Axis bottom() const { return top() + box.height; }
    Span row(Axis y) const {
        // Test pixel centers. Mirrored rows use identical arithmetic.
        double dy = double(2*(y-top())+1-box.height)/box.height;
        Axis inset = Axis(std::ceil((box.width*(1-std::sqrt(1-dy*dy))-1)*0.5));
        return {box.x+inset, Axis(box.x)+box.width-inset};
    }
};

struct Circle {
    Point center;
    Axis radius;
    Axis top() const { return center.y-radius; }
    Axis bottom() const { return center.y+radius+1; }
    Span row(Axis y) const {
        Axis dy = y-center.y;
        Axis n = radius*radius-dy*dy;
        Axis dx = Axis(std::sqrt(double(n)));
        if (dx*dx > n) --dx;
        return {center.x-dx, center.x+dx+1};
    }
};

struct Triangle {
    Point a,b,c;
    Triangle(Point first, Point second, Point third) : a(first), b(second), c(third) {
        if (a.y > b.y) std::swap(a,b);
        if (b.y > c.y) std::swap(b,c);
        if (a.y > b.y) std::swap(a,b);
    }
    Axis top() const { return a.y; }
    Axis bottom() const { return Axis(c.y)+1; }

    static Axis edge(Point p, Point q, Axis y) {
        // A product of two full 32-bit coordinate differences fits unsigned 64.
        Axis dx = Axis(q.x)-p.x;
        std::uint64_t height = Axis(q.y)-p.y;
        std::uint64_t n = std::uint64_t(std::abs(dx)) * (y-p.y);
        Axis offset = (n+height/2)/height;
        return dx < 0 ? p.x-offset : p.x+offset;
    }
    Span row(Axis y) const {
        if (a.y == c.y)
            return {std::min({a.x,b.x,c.x}), Axis(std::max({a.x,b.x,c.x}))+1};
        Axis x = edge(a,c,y);
        Axis z = y < b.y || b.y == c.y ? edge(a,b,y) : edge(b,c,y);
        return {std::min(x,z), std::max(x,z)+1};
    }
};
}
