# Amber8 changelog

## 1.0.0-rc.1

- Phase 6.9 ships a portable core and a self-contained experimental SDL3 bundle. See the [package guide](docs/RELEASE.md) for verification and build commands.

- Phase 6.1 introduces the portable umbrella header, geometry helpers, validated style types, typed results and compile-time version information.
- Canvas accepts typed points and rectangles for basic drawing. See the migration guide for positional calls removed by RC1.
- `make test-api` checks the isolated C++17 consumer, header independence, compile-time rejection and runtime validation.

- Phase 6.2 makes Canvas move-only. Replace implicit copies with `clone()` and recreate views after ownership transfers.
- [CanvasView and partial updates](docs/api/canvas.md) add nested clipping, fixed-capacity update lists and retryable presentation. The SDL showroom uses automatic upload bounds for Spectrum.

- Phase 6.3 adds [typed colors, palettes, shapes and opacity](docs/api/colors.md). Wrap numeric drawing colors in `Color{...}`. Use `std::uint32_t*` for raw framebuffer access. Palette changes request a full repaint.
- Experimental glow and scanlines are opt-in through `<amber8/effects.hpp>`. Measure them separately with `make benchmark-effects`.

- Phase 6.8.1 adds a station directory (source checkout) to both showrooms and a native fullscreen readback tour.
- Phase 6.8 adds the [application guide](docs/USING-AMBER8.md), [header inventory](docs/API.md), [timing reference](docs/api/animation.md) and [migration guide](docs/MIGRATION.md). Replace positional pixel, rectangle, line and custom-ramp sprite calls with typed arguments. Packed sprite arrays remain compatible.
- Phase 6.7 migrates [widgets and menus](docs/api/widgets.md) to Point and Rect and adds TextInput, ScrollView, ListView and Scrollbar. Applications supply editable storage, list data and clipboard access.
- Phase 6.6 adds [typed events](docs/api/input.md) and [layout and viewport mapping](docs/api/layout.md). SDL and browser displays now share integer scaling and reject letterbox hits.
- Phase 6.5 adds [sprite transforms and binary views](docs/api/sprites.md), checked raw and v1 readers, paired fixtures and a caller-buffer writer. Existing compiled sprite headers remain usable.
- Phase 6.4 replaces positional text arguments with [TextStyle and typed placement](docs/api/typography.md). Fitting and measurement now share scaled glyph bounds, including Bold expansion. Added nine anchors, word and character wrapping, line spacing, clipping and ellipsis.

See the [guide](docs/api/geometry.md) and roadmap (source checkout) for current coverage and remaining validation.
