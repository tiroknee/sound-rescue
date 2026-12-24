# Amber8 1.0.0-rc.3 packages

Upgrading from [RC1](https://github.com/tiroknee/amber8/releases/tag/v1.0.0-rc.1)? Follow the [migration guide](MIGRATION.md) before switching to RGB sprites and application-owned colors.

## RC3 downloads

Download one ZIP and SHA256SUMS from the [RC3 prerelease](https://github.com/tiroknee/amber8/releases/tag/v1.0.0-rc.3). GitHub’s automatic source archives contain the development checkout.

Build with `make test-package` from a clean commit. The ZIPs and SHA256SUMS are in `build/release/1.0.0-rc.3/`. RC2 consumers can rebuild unchanged. The showroom font specimens and Pi build tools stay in the development checkout.

- `amber8-core-1.0.0-rc.3.zip` contains the portable C++17 headers, [application guide](USING-AMBER8.md), API reference and [status example](../examples/status/main.cpp).
- `amber8-sdl3-1.0.0-rc.3.zip` includes the same distribution plus the experimental SDL3 adapter and single-frame example (source checkout). Supply SDL3 development headers and libraries separately.

Compare the output of `shasum -a 256 amber8-*.zip` with the matching lines in SHA256SUMS. Extract the ZIP and run these commands from its top-level directory.

```sh
c++ -std=c++17 -Iinclude examples/status/main.cpp -o status
./status
```

The example writes before.ppm and after.ppm. To smoke-test the SDL3 bundle with pkg-config, run the following. The program presents one frame and exits.

```sh
c++ -std=c++17 -Iinclude -Ibackends examples/sdl3/main.cpp $(pkg-config --cflags --libs sdl3) -o frame
SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software ./frame
```

Keep VERSION, REVISION (Amber8 commit), LICENSE and the original [license](../reference/LICENSE) and [revision](../reference/REVISION) with redistributed code. Pin the whole bundle together. See the [changelog](../CHANGELOG.md) and [migration guide](MIGRATION.md).

## Maintaining a release from a clean source checkout

Run `make package` to create both ZIPs and SHA256SUMS under `build/release/1.0.0-rc.3/`. Run `make test-package` to rebuild, check both inventories and checksums, extract into fresh directories, compile and run the status application against each copy, compare its reviewed frames and exercise SDL3 with a software renderer. Only the SDL3 check needs that SDK. Keep the tag on the recorded commit. Physical displays and RNET require separate validation.
