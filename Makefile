CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra
VERSION := $(shell cat VERSION)
CPPFLAGS += -DSOUND_RESCUE_VERSION='"$(VERSION)"' -Isrc -Ivendor/amber8/include -Ivendor/amber8/backends
HEADERS := $(wildcard src/*.hpp vendor/amber8/include/amber8/*.hpp)
SDL_FLAGS ?= $(shell pkg-config --cflags --libs sdl3)
ifneq ($(wildcard /opt/homebrew/include/SDL3/SDL.h),)
SDL_FLAGS := -I/opt/homebrew/include -L/opt/homebrew/lib -lSDL3
endif

build/sound-rescue: src/main.cpp vendor/amber8/backends/sdl3/input.hpp $(HEADERS) Makefile VERSION
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(SDL_FLAGS)

build/test: tests/test.cpp $(HEADERS) Makefile VERSION
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

.PHONY: run test
run: build/sound-rescue
	./build/sound-rescue

test: build/test
	./build/test

.PHONY: app smoke
app: build/sound-rescue
	mkdir -p "build/Sound Rescue.app/Contents/MacOS"
	bash tools/app-info.sh "build/Sound Rescue.app/Contents/Info.plist"
	cp $< "build/Sound Rescue.app/Contents/MacOS/"

smoke: build/sound-rescue
	SDL_VIDEO_DRIVER=dummy $< --smoke
	SDL_VIDEO_DRIVER=dummy $< --smoke --plain

.PHONY: package-mac
package-mac:
	bash tools/package-mac.sh

.PHONY: package-armv6 package-arm64 package-pi release
package-armv6 package-arm64:
	bash tools/package-pi.sh $(@:package-%=%)

package-pi: package-armv6 package-arm64

.PHONY: package-windows
package-windows:
	bash tools/package-windows.sh

release: test package-mac package-windows package-pi
	cd build/release && shasum -a 256 sound-rescue-$(VERSION)-macos-universal.zip \
		sound-rescue-$(VERSION)-windows-x64.zip \
		sound-rescue-$(VERSION)-armhf.deb sound-rescue-$(VERSION)-arm64.deb \
		> SHA256SUMS && shasum -a 256 -c SHA256SUMS
