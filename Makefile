SHELL := /bin/bash

# Override on machines with a different install path: XPLANE_ROOT="/path/to/X-Plane 12" make install
XPLANE_ROOT ?= /Users/robertw/X-Plane 12
# XPLaunch keeps the plugins in xplaunchData/Plugins and symlinks them into
# Resources/plugins; without it, Resources/plugins is the real thing.
PLUGIN_ROOT := $(shell [ -d "$(XPLANE_ROOT)/xplaunchData/Plugins" ] \
                 && echo "$(XPLANE_ROOT)/xplaunchData/Plugins" \
                 || echo "$(XPLANE_ROOT)/Resources/plugins")
PLUGIN_DIR  := $(PLUGIN_ROOT)/xp_dataref_recorder
# The pilot's configs and recorder.cfg; the plugin finds it with XPLMGetPrefsPath.
PREFS_DIR   := $(XPLANE_ROOT)/Output/preferences/xp_dataref_recorder

SDK_SENTINEL    := sdk/XPLM/XPLMPlugin.h
IMGUI_SENTINEL  := vendor/imgui/imgui.h
JSON_SENTINEL   := vendor/json.hpp
CATCH2_SENTINEL := vendor/catch2/catch_amalgamated.hpp
ABOUT_SENTINEL  := vendor/xp_wellys_about/src/wellys_about.hpp

DEPS := $(SDK_SENTINEL) $(IMGUI_SENTINEL) $(JSON_SENTINEL) $(CATCH2_SENTINEL) $(ABOUT_SENTINEL)

.PHONY: help all setup hooks build test install format format-check lint sanitize dist build-windows release cleanup-tags clean distclean

.DEFAULT_GOAL := help

help:
	@echo "xp_dataref_recorder - records the datarefs of a JSON config to CSV"
	@echo ""
	@echo "Usage: make <target>"
	@echo ""
	@echo "  setup           Download SDK, Dear ImGui, nlohmann/json, Catch2, xp_wellys_about"
	@echo "  build           Configure + compile -> build/xp_dataref_recorder.xpl"
	@echo "  test            Build and run the unit tests"
	@echo "  install         Code-sign and copy the plugin and configs/ into X-Plane"
	@echo "  dist            Package a macOS ZIP for another machine -> dist/"
	@echo "  format          clang-format src/ and tests/"
	@echo "  format-check    Fail if anything is not formatted"
	@echo "  lint            clang-tidy"
	@echo "  sanitize        Unit tests under ASan + UBSan"
	@echo "  release         make release VERSION=x.y.z - checks, commits VERSION.txt, tags, pushes"
	@echo "  clean           Remove build directories"
	@echo "  distclean       clean + remove sdk/ and vendor/"

all: format build lint test

setup: $(DEPS) hooks
	@echo "Setup complete. Run 'make build' to compile."

hooks:
	@git config core.hooksPath .githooks
	@echo "Git hooks enabled (.githooks/)."

$(DEPS): tools/fetch_dependencies.sh
	@bash tools/fetch_dependencies.sh
	@touch $(DEPS)

build: $(DEPS)
	@echo "=== Building xp_dataref_recorder ==="
	cmake -B build -DCMAKE_BUILD_TYPE=Release -Wno-dev
	cmake --build build --parallel
	@file build/xp_dataref_recorder.xpl

test: build
	@./build/xp_dataref_recorder_tests

# The plugin and the shipped configs are ours and always replaced; the pilot's configs live
# in $(PREFS_DIR) and are never touched here.
install: build
	@mkdir -p "$(PLUGIN_DIR)/mac_x64" "$(PLUGIN_DIR)/configs"
	@cp build/xp_dataref_recorder.xpl "$(PLUGIN_DIR)/mac_x64/"
	@xattr -dr com.apple.quarantine "$(PLUGIN_DIR)/mac_x64/xp_dataref_recorder.xpl" 2>/dev/null || true
	@codesign --force --deep --sign - "$(PLUGIN_DIR)/mac_x64/xp_dataref_recorder.xpl"
	@rm -f "$(PLUGIN_DIR)/configs/"*.json
	@cp configs/*.json "$(PLUGIN_DIR)/configs/"
	@mkdir -p "$(PREFS_DIR)"
	@echo "Installed: $(PLUGIN_DIR)"
	@echo "Your configs: $(PREFS_DIR)"

FORMAT_SOURCES := $(wildcard src/*.cpp src/*/*.cpp src/*/*.hpp tests/*.cpp)

format:
	clang-format -i $(FORMAT_SOURCES)

format-check:
	@clang-format --dry-run -Werror $(FORMAT_SOURCES)

lint: $(DEPS)
	cmake -B build-lint -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_OSX_ARCHITECTURES=arm64 -Wno-dev
	clang-tidy -p build-lint --extra-arg="-isysroot" --extra-arg="$(shell xcrun --show-sdk-path)" src/*.cpp src/*/*.cpp

sanitize: $(DEPS)
	cmake -B build-sanitize -DCMAKE_BUILD_TYPE=Debug -DDATAREF_RECORDER_SANITIZE=ON -DCMAKE_OSX_ARCHITECTURES=arm64 -Wno-dev
	cmake --build build-sanitize --target xp_dataref_recorder_tests --parallel
	@ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./build-sanitize/xp_dataref_recorder_tests

DIST_VERSION := $(shell cat VERSION.txt 2>/dev/null || echo SNAPSHOT)
DIST_NAME    := xp_dataref_recorder-$(DIST_VERSION)-macos
DIST_STAGE   := dist/$(DIST_NAME)/xp_dataref_recorder

dist: build
	@rm -rf "dist/$(DIST_NAME)" "dist/$(DIST_NAME).zip"
	@mkdir -p "$(DIST_STAGE)/mac_x64" "$(DIST_STAGE)/configs"
	@cp build/xp_dataref_recorder.xpl "$(DIST_STAGE)/mac_x64/"
	@xattr -cr "$(DIST_STAGE)/mac_x64/xp_dataref_recorder.xpl" 2>/dev/null || true
	@codesign --force --deep --sign - "$(DIST_STAGE)/mac_x64/xp_dataref_recorder.xpl"
	@cp configs/*.json "$(DIST_STAGE)/configs/"
	@cp LICENSE THIRD-PARTY-NOTICES.md README.md RELEASE.md "dist/$(DIST_NAME)/"
	@cd dist && zip -qr "$(DIST_NAME).zip" "$(DIST_NAME)"
	@rm -rf "dist/$(DIST_NAME)"
	@echo "  dist/$(DIST_NAME).zip"

build-windows: $(DEPS)
	cmake -B build -A x64
	cmake --build build --config Release

release:
	@if ! [[ "$(VERSION)" =~ ^[0-9]+\.[0-9]+\.[0-9]+$$ ]]; then echo "Usage: make release VERSION=1.2.3"; exit 1; fi
	@if [ "$$(git rev-parse --abbrev-ref HEAD)" != "main" ]; then echo "Releases are cut from main."; exit 1; fi
	@if ! git diff --quiet || ! git diff --cached --quiet; then echo "Uncommitted changes present."; exit 1; fi
	$(MAKE) format-check lint test
	@echo "$(VERSION)" > VERSION.txt
	@git add VERSION.txt
	@git diff --cached --quiet || git commit -m "release $(VERSION)"
	@git push origin main
	@git tag -a "v$(VERSION)" -m "Release $(VERSION)"
	@git push origin "v$(VERSION)"

cleanup-tags:
	git fetch --prune --prune-tags origin

clean:
	rm -rf build build-lint build-sanitize dist

distclean: clean
	rm -rf sdk/ vendor/
