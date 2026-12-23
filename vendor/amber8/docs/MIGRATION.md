# Migrating to the 1.0 API

RC2 changes the prerelease sprite contract before stable 1.0. Keep RC1 headers and assets together until you convert them.

## Application colors in RC2

Replace `Theme` with [WidgetStyle](api/widgets.md). Rename paper and text to background and foreground. Accent, muted and track keep their names. Replace `ui.colors()` with `ui.style`. The example styles (source checkout) reproduce the original three designs.

Remove `Palette`, `setPalette()` and `palette()` calls. Keep the selected colors in your application and pass a style to each widget group. Replace `Paint` with `Color` and `Shade{n}` with a color such as `ramp(style.accent)[n]` for an index from 0 through 7. For custom ramps retain the original RGB array. The default drawing color is now white and the default background black. To preserve the old green background clear explicitly with `Color{0x020c09}` before blending. On theme changes refresh any tinted artwork, invalidate and repaint.

## Replace positional calls

The table assumes `using namespace amber8` and an application constant such as `constexpr Color ink{0x89ffad};` for the old green.

| Earlier form | Current form |
|---|---|
| `c.pixel(x,y,ink,a)` | `c.pixel(Point{x,y},ink,Opacity{a})` |
| `c.rect(x,y,w,h,ink,a)` | `c.rect(Rect{x,y,w,h},ink,Opacity{a})` |
| `c.line(x,y,u,v,ink,n,a)` | `c.line(Point{x,y},Point{u,v},ink,StrokeWidth{n},Opacity{a})` |
| `c.text(title,x,y,2,ink)` | `c.text(title,Point{x,y},TextStyle{Scale{2},ink})` |
| `icon.draw(c,x,y,colors,2)` | `icon.draw(c,Point{x,y},SpriteStyle{Scale{2}})` |
| `ui.meter(x,y,w,percent)` | `ui.meter(Rect{x,y,w,10},percent)` |
| `menu.row(ui,x,y,gap)` | `menu.row(ui,Point{x,y},gap)` |
| `menu.list(ui,x,y,w,2)` | `menu.list(ui,Rect{x,y,w,60})` |

Use [typed ranges](api/geometry.md) before converting runtime values. Skip zero-scale sprites explicitly. Supply `Color{rgb}` for raw RGB integers. Use [named alignment](api/typography.md) and a shared TextStyle for both measuring and rendering. Pass the full available pixel width to `font::fit`. Compare odd-width alignment, spacing, Bold bounds and clipped edges with your previous screens.

## Ownership and presentation

Replace a copied Canvas with a reference for shared drawing, a `region()` for clipping or `clone()` for independent pixels. Moving a Canvas invalidates borrowed views. Keep editable buffers, menu titles, sprite bytes and list providers alive. Route key presses and committed text separately. Use [typed controls](api/widgets.md) and [logical positions](api/layout.md).

Replace unconditional frame uploads with [present](api/canvas.md). Repaint after a model change, submit pending regions and retry failed uploads. A successful idle call has no callback. Use the framebuffer stride even for narrow rectangles.

## Assets and upgrades

Replace `Sprite<W,H,Bits,Masked>` with `Sprite<W,H>` or `Sprite<W,H,Mask::Binary>` and supply RGB triples. Remove the ramp argument from draw calls. Replace `Depth` and the mask boolean in raw views with the optional `Mask` argument. Pixel reads now return RGB or −1. See [validated views](api/sprites.md).

For RC1 headers, change the generated type to `artwork::Packed<W,H,Bits,Masked>` from packed.hpp (source checkout) and call `.expand(colors)` with your eight-color ramp. Cache the RGB result until the theme changes. The experimental editor moved to the examples (source checkout). Its raw 128-byte save files remain readable there.

For headered v1 assets run the converter (source checkout) in the source checkout with your eight RRGGBB colors in shade order. This example uses grayscale. The destination must be new.

```sh
python3 tools/convert_sprite.py old.a8 new.a8 000000 242424 494949 6d6d6d 929292 b6b6b6 dbdbdb ffffff
```

The converter preserves the LSB-first mask and hidden colors. RNET storage migration remains a separate integration step.

Before upgrading, compile the existing consumer and compare its synthetic frames and packed fixtures. Stable 1.x commitments cover documented source and assets. Deprecations require a documented migration path before major-version removal. Experimental and internal interfaces are listed in the [API overview](API.md).
