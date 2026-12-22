CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra
CPPFLAGS += -Isrc -Ivendor/amber8/include -Ivendor/amber8/backends
HEADERS := $(wildcard src/*.hpp vendor/amber8/include/amber8/*.hpp)
SDL_FLAGS ?= $(shell pkg-config --cflags --libs sdl3)
ifneq ($(wildcard /opt/homebrew/include/SDL3/SDL.h),)
SDL_FLAGS := -I/opt/homebrew/include -L/opt/homebrew/lib -lSDL3
endif

build/sound-rescue: src/main.cpp vendor/amber8/backends/sdl3/input.hpp $(HEADERS) Makefile
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(SDL_FLAGS)

build/test: tests/test.cpp $(HEADERS) Makefile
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
	cp src/Info.plist "build/Sound Rescue.app/Contents/"
	cp $< "build/Sound Rescue.app/Contents/MacOS/"

smoke: build/sound-rescue
	SDL_VIDEO_DRIVER=dummy $< --smoke
	SDL_VIDEO_DRIVER=dummy $< --smoke --plain

.PHONY: package-mac
package-mac:
	bash tools/package-mac.sh
