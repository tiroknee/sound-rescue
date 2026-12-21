#include <amber8/amber8.hpp>
#include <fstream>

int main() {
    using namespace amber8;
    Canvas screen{192,80};
    constexpr Color paper{0x09131e};
    constexpr Rect status{16,36,160,28};
    bool ready = false;
    int submissions = 0;

    auto pump = [&] {
        auto repaint = screen.consumeRepaint();
        if (repaint.full()) {
            screen.clear(paper);
            screen.text("STATION 7", Point{16,10}, TextStyle{Scale{2}, Color{0xd2ebff}});
            screen.rect({16,30,160,1}, Color{0x395266});
        }
        if (!repaint.empty()) {
            Color accent = ready ? Color{0x30c060} : Color{0xe09020};
            screen.rect(status, paper);
            screen.text(ready ? "READY" : "WAIT", Point{16,40}, TextStyle{Scale{3}, accent});
            screen.rect({144,40,32,20}, accent);
        }
        return screen.present([&](const std::uint32_t* pixels, const DirtyRegions&) {
            std::ofstream file(ready ? "after.ppm" : "before.ppm", std::ios::binary);
            file << "P6\n" << screen.width() << ' ' << screen.height() << "\n255\n";
            for (int i = 0; i < screen.width()*screen.height(); ++i)
                for (int shift : {16,8,0})
                    file.put(static_cast<char>((pixels[i] >> shift) & 255));
            file.close();
            ++submissions;
            return file.good();
        });
    };
    if (!pump() || !pump() || submissions != 1) return 1;
    ready = true;
    screen.invalidate(status);
    return pump() && submissions == 2 ? 0 : 1;
}
