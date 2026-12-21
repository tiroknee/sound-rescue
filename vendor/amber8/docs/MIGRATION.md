# Migrating to the 1.0 API

The current build is the first release candidate, `1.0.0-rc.1`. Pin both headers and documentation together. There is no previous stable 1.x release. The first candidate establishes the source and asset fixtures for later compatibility checks.

## Replace positional calls

The table assumes `using namespace amber8`. Keep your original pixel coordinates. Use `ink` explicitly when preserving the original green across palette changes. The typed default is shade 7 of the active palette.

| Earlier form | Current form |
|---|---|
| `c.pixel(x,y,ink,a)` | `c.pixel(Point{x,y},ink,Opacity{a})` |
| `c.rect(x,y,w,h,ink,a)` | `c.rect(Rect{x,y,w,h},ink,Opacity{a})` |
| `c.line(x,y,u,v,ink,n,a)` | `c.line(Point{x,y},Point{u,v},ink,StrokeWidth{n},Opacity{a})` |
| `c.text(title,x,y,2,ink)` | `c.text(title,Point{x,y},TextStyle{Scale{2},ink})` |
| `icon.draw(c,x,y,colors,2)` | `icon.draw(c,Point{x,y},colors,SpriteStyle{Scale{2}})` |
| `ui.meter(x,y,w,percent)` | `ui.meter(Rect{x,y,w,10},percent)` |
| `menu.row(ui,x,y,gap)` | `menu.row(ui,Point{x,y},gap)` |
| `menu.list(ui,x,y,w,2)` | `menu.list(ui,Rect{x,y,w,60})` |

Use [typed ranges](api/geometry.md) before converting runtime values. Skip zero-scale sprites explicitly. Supply `Color{rgb}` for raw RGB integers. Use [named alignment](api/typography.md) and a shared TextStyle for both measuring and rendering. Pass the full available pixel width to `font::fit`. Compare odd-width alignment, spacing, Bold bounds and clipped edges with your previous screens.

## Ownership and presentation

Replace a copied Canvas with a reference for shared drawing, a `region()` for clipping or `clone()` for independent pixels. Moving a Canvas invalidates borrowed views. Keep editable buffers, menu titles, sprite bytes and list providers alive. Route key presses and committed text separately. Use [typed controls](api/widgets.md) and [logical positions](api/layout.md).

Replace unconditional frame uploads with [present](api/canvas.md). Repaint after a model change, submit pending regions and retry failed uploads. A successful idle call has no callback. Use the framebuffer stride even for narrow rectangles.

## Assets and upgrades

Recompile generated Sprite headers unchanged. Packed pixels remain LSB-first with an independent optional mask. Preserve opaque zero. Use [validated views](api/sprites.md) for raw bytes or version 1 files. Only convert known legacy MSB-first data at a versioned application boundary. Length alone cannot identify bit order. RNET migration belongs to a later integration phase.

Before upgrading, compile the existing consumer and compare its synthetic frames and packed fixtures. Stable 1.x commitments cover documented source and assets. Deprecations require a documented migration path before major-version removal. Experimental and internal interfaces are listed in the [API overview](API.md).
