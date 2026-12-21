#pragma once
#include "sprite.hpp"
#include <cstdlib>
#include "widgets.hpp"

namespace amber8 {
// A 640x360 editor. Hosts supply logical pointer coordinates and handle storage.
class PixelEditor {
public:
    using Icon = Sprite<16,16,3,true>;
    enum class Command { none, left, right, up, down, lighter, darker, paint, erase,
                         undo, clear, restore, save, load, header };
    static constexpr int left=16, top=44, cell=18;
    explicit PixelEditor(Icon initial={}) : original(initial), image(initial) {}
    const Icon& sprite() const { return image; }
    bool canUndo() const { return count!=0; }
    void endStroke() { dragging=false; }
    void replace(const Icon& next) {
        endStroke();
        if (image.data!=next.data) { remember(); image=next; }
    }
    void apply(Command cmd) {
        endStroke();
        switch (cmd) {
        case Command::left:  x=std::max(0,x-1); break;
        case Command::right: x=std::min(15,x+1); break;
        case Command::up:    y=std::max(0,y-1); break;
        case Command::down:  y=std::min(15,y+1); break;
        case Command::lighter: brush=(brush+1)%8; break;
        case Command::darker: brush=(brush+7)%8; break;
        case Command::paint: case Command::erase:
            begin(x,y,cmd==Command::erase); endStroke(); break;
        case Command::undo:
            if (count) {
                head=(head+history.size()-1)%history.size();
                image=history[head];
                --count;
            }
            break;
        case Command::clear: replace({}); break;
        case Command::restore: replace(original); break;
        default: break; // Storage commands belong to the host.
        }
    }
    Command press(int px,int py,bool erase=false) {
        endStroke();
        if (inside(px,py)) begin((px-left)/cell,(py-top)/cell,erase);
        else if (!erase && px>=324 && px<612 && py>=164 && py<194)
            brush=(px-324)/36;
        else if (!erase)
            for (const auto& b:buttons)
                if (px>=b.x && px<b.x+96 && py>=b.y && py<b.y+26) return b.cmd;
        return Command::none;
    }
    bool drag(int px,int py) {
        if (!dragging) return false;
        if (!inside(px,py)) { connected=false; return false; }
        int nx=(px-left)/cell,ny=(py-top)/cell;
        if (connected && nx==x && ny==y) return false;
        int steps=connected ? std::max(std::abs(nx-x),std::abs(ny-y)) : 0;
        for (int i=1;i<steps;++i)
            put((x*(steps-i)+nx*i+steps/2)/steps,(y*(steps-i)+ny*i+steps/2)/steps);
        x=nx; y=ny; connected=true;
        put(x,y);
        return true;
    }

    void draw(Canvas& c,Theme t,std::string_view status={}) const {
        auto colors=ramp(t.accent);
        c.clear(t.paper);
        c.text("PIXEL EDITOR", Point{left, 13}, TextStyle{Scale{2}, t.accent});
        c.text("16 x 16", Point{222, 13}, TextStyle{Scale{2}, t.muted});
        c.text("PREVIEW", Point{324, 13}, TextStyle{Scale{2}, t.muted});
        for (int j=0;j<16;++j) for (int i=0;i<16;++i) {
            int v=image.at(i,j), a=left+cell*i, b=top+cell*j;
            if (i==x && j==y) c.rect({a-1,b-1,cell+1,cell+1},t.text);
            int inset=(i==x && j==y)?2:0;
            c.rect({a+inset,b+inset,cell-1-2*inset,cell-1-2*inset},
                   v<0 ? ((i+j)%2?t.track:blend(t.track,t.paper,.5)) : colors[v]);
        }
        TextStyle caption{Scale{1}, t.muted};
        caption.horizontal = HorizontalAlign::Center;
        int pos=324;
        for (int s : {1,2,4,6}) {
            image.draw(c,{pos,top+48-8*s},colors,SpriteStyle{Scale{s}});
            char label[]={char('0'+s),'x',0};
            c.text(label, Point{pos+8*s, 146}, caption);
            pos+=16*s+26;
        }
        caption.scale = Scale{2};
        for (int i=0;i<8;++i) {
            int a=324+36*i;
            c.rect({a,164,34,30},i==brush?t.text:t.track);
            c.rect({a+2,166,30,26},colors[i]);
            char digit[]={char('0'+i),0};
            caption.color = i<4 ? t.text : t.paper;
            c.text(digit, Point{a+17, 172}, caption);
        }
        Widgets ui{c,t};
        for (const auto& b:buttons) {
            c.rect({b.x,b.y,96,26},t.track);
            ui.button({b.x,b.y,96,26},b.name,false,b.cmd!=Command::undo || canUndo());
        }
        c.text("Arrows move   Space paint", Point{324, 278}, TextStyle{Scale{2}, t.text});
        c.text("Tab shade     X erase", Point{324, 300}, TextStyle{Scale{2}, t.text});
        c.text(status.empty()?"6 Compare   T Theme":status, Point{324, 327}, TextStyle{Scale{2}, t.accent});
        c.text("Drag to paint / Right drag to erase", Point{left, 343}, TextStyle{Scale{1}, t.muted});
    }
private:
    struct Button { int x,y; const char* name; Command cmd; };
    inline static constexpr Button buttons[]={
        {320,207,"U Undo",Command::undo},{422,207,"N New",Command::clear},
        {524,207,"R Reset",Command::restore},{320,239,"S Save",Command::save},
        {422,239,"L Load",Command::load},{524,239,"H C++",Command::header}};
    Icon original,image;
    std::array<Icon,64> history{};
    unsigned head=0,count=0;
    int x=0,y=0,brush=7,value=7;
    bool dragging=false,connected=false,snapshotted=false;
    static bool inside(int a,int b) {
        return a>=left && a<left+16*cell && b>=top && b<top+16*cell;
    }
    void remember() {
        history[head]=image;
        head=(head+1)%history.size();
        if (count<history.size()) ++count;
    }
    void begin(int col,int row,bool erase) {
        x=col; y=row; value=erase?-1:brush;
        dragging=connected=true;
        snapshotted=false;
        put(x,y);
    }
    void put(int col,int row) {
        if (image.at(col,row)==value) return;
        if (!snapshotted) { remember(); snapshotted=true; }
        unsigned i=row*16+col;
        auto& mask=image.data[Icon::bytes+i/8];
        if (value<0) mask&=~(1u<<(i%8));
        else mask|=1u<<(i%8);
        for (unsigned b=0;b<3;++b) {
            unsigned bit=3*i+b;
            auto& byte=image.data[bit/8];
            byte&=~(1u<<(bit%8));
            if (value>=0 && (value&(1<<b))) byte|=1u<<(bit%8);
        }
    }
};
}
