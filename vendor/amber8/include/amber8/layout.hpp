#pragma once
#include "geometry.hpp"
#include "style.hpp"

namespace amber8::layout {
struct Insets { int left=0, top=0, right=0, bottom=0; };
enum class Axis { Horizontal, Vertical };
struct Split { Rect first, second; };

// Apply margins or padding inside a rectangle. Consume the leading edges first.
constexpr Rect inset(Rect r, Insets edges) {
    if (r.empty()) return {r.x,r.y,0,0};
    int x=std::clamp(edges.left,0,r.width), y=std::clamp(edges.top,0,r.height);
    auto p=r.origin().movedBy(x,y);
    return {p.x,p.y,std::max(0,r.width-x-std::max(0,edges.right)),
                    std::max(0,r.height-y-std::max(0,edges.bottom))};
}
constexpr Split split(Rect r, Axis axis, int pixels) {
    if (r.empty()) return {{r.x,r.y,0,0},{r.x,r.y,0,0}};
    if (axis==Axis::Horizontal) {
        int n=std::clamp(pixels,0,r.width);
        return {{r.x,r.y,n,r.height},{r.movedBy(n,0).x,r.y,r.width-n,r.height}};
    }
    int n=std::clamp(pixels,0,r.height);
    return {{r.x,r.y,r.width,n},{r.x,r.movedBy(0,n).y,r.width,r.height-n}};
}
constexpr Split proportional(Rect r, Axis axis, int part, int total) {
    int length=axis==Axis::Horizontal ? r.width : r.height;
    int pixels=total>0 ? int(std::int64_t(length)*std::clamp(part,0,total)/total) : 0;
    return split(r,axis,pixels);
}
constexpr Rect cell(Rect r, Axis axis, int index, int count) {
    if (r.empty() || index<0 || index>=count) return {r.x,r.y,0,0};
    // Compute both boundaries from the original extent to avoid cumulative drift.
    auto start=proportional(r,axis,index,count).second;
    auto end=proportional(r,axis,index+1,count).second;
    if (axis==Axis::Horizontal) start.width-=end.width;
    else start.height-=end.height;
    return start;
}
constexpr Rect row(Rect r, int index, int count) { return cell(r,Axis::Vertical,index,count); }
constexpr Rect column(Rect r, int index, int count) { return cell(r,Axis::Horizontal,index,count); }

constexpr Rect align(Rect r, Size size, HorizontalAlign h=HorizontalAlign::Center,
                     VerticalAlign v=VerticalAlign::Middle) {
    if (r.empty() || size.empty()) return {r.x,r.y,0,0};
    int w=std::min(r.width,size.width), height=std::min(r.height,size.height);
    int x=h==HorizontalAlign::Left ? 0 : h==HorizontalAlign::Right ? r.width-w : (r.width-w)/2;
    int y=v==VerticalAlign::Top ? 0 : v==VerticalAlign::Bottom ? r.height-height : (r.height-height)/2;
    auto p=r.origin().movedBy(x,y);
    return {p.x,p.y,w,height};
}
}
