#!/usr/bin/env bash
# Downloads the X-Plane SDK, Dear ImGui, nlohmann/json, Catch2 and xp_wellys_about into sdk/ and vendor/.
#
# A script rather than Makefile recipes because the Windows CI runner has bash but no
# dependable GNU make, and a second copy of these URLs would be a second set of versions
# to keep in step. Each part is guarded by the version it finds, so re-running is free.
#
# There is no one tool that unpacks a ZIP everywhere: Git for Windows ships GNU tar, which
# refuses them ("This does not look like a tar archive"), and macOS ships no unzip on some
# stripped installs. extract_zip tries what is there — the .tar.gz below needs no such care.
set -euo pipefail

cd "$(dirname "$0")/.."

extract_zip() {
    local archive="$1" destination="$2"
    mkdir -p "$destination"
    if command -v unzip >/dev/null 2>&1; then
        unzip -q "$archive" -d "$destination"
    elif command -v python3 >/dev/null 2>&1; then
        python3 -m zipfile -e "$archive" "$destination"
    elif command -v python >/dev/null 2>&1; then
        python -m zipfile -e "$archive" "$destination"
    elif [ -x /c/Windows/System32/tar.exe ]; then
        /c/Windows/System32/tar.exe -xf "$archive" -C "$destination"
    else
        echo "No tool available to unpack $archive (need unzip, python or bsdtar)." >&2
        return 1
    fi
}

IMGUI_VERSION=1.93.0
CATCH2_VERSION=3.16.1
JSON_VERSION=3.12.0
# The "About" page shared by all of thWelly's plugins: github.com/rwellinger/xp_wellys_about
ABOUT_VERSION=1.0.0

# The version a vendored copy carries, read from its own header: a sentinel alone kept an
# old copy on every machine that had fetched one, long after the version here moved on.
imgui_vendored() {
    sed -n 's/^#define IMGUI_VERSION  *"\([^"]*\)".*/\1/p' vendor/imgui/imgui.h 2>/dev/null
}

catch2_vendored() {
    local header=vendor/catch2/catch_amalgamated.hpp
    [ -f "$header" ] || return 0
    printf '%s.%s.%s' \
        "$(sed -n 's/^#define CATCH_VERSION_MAJOR \([0-9]*\)/\1/p' "$header")" \
        "$(sed -n 's/^#define CATCH_VERSION_MINOR \([0-9]*\)/\1/p' "$header")" \
        "$(sed -n 's/^#define CATCH_VERSION_PATCH \([0-9]*\)/\1/p' "$header")"
}

about_vendored() {
    tr -d '[:space:]' < vendor/xp_wellys_about/VERSION.txt 2>/dev/null || true
}

fetch_sdk() {
    [ -f sdk/XPLM/XPLMPlugin.h ] && return 0
    echo "Downloading X-Plane SDK..."
    local tmp
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' RETURN
    curl -fsSL "https://developer.x-plane.com/wp-content/plugins/code-sample-generation/sdk_zip_files/XPSDK430.zip" \
         -o "$tmp/sdk.zip"
    extract_zip "$tmp/sdk.zip" "$tmp/sdk_extracted"
    mkdir -p sdk/XPLM sdk/XPWidgets sdk/Libraries/Win sdk/Libraries/Mac
    find "$tmp/sdk_extracted" -path "*/CHeaders/XPLM/*.h"    -exec cp {} sdk/XPLM/ \;
    find "$tmp/sdk_extracted" -path "*/CHeaders/Widgets/*.h" -exec cp {} sdk/XPWidgets/ \;
    find "$tmp/sdk_extracted" -path "*/Libraries/Win/*.lib"  -exec cp {} sdk/Libraries/Win/ \;
    find "$tmp/sdk_extracted" -maxdepth 4 -name "*.framework" -exec cp -R {} sdk/Libraries/Mac/ \; 2>/dev/null || true
    echo "SDK headers installed."
}

fetch_imgui() {
    [ "$(imgui_vendored)" = "$IMGUI_VERSION" ] && return 0
    rm -rf vendor/imgui
    echo "Downloading Dear ImGui v$IMGUI_VERSION..."
    local tmp src
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' RETURN
    mkdir -p vendor/imgui/backends
    curl -fsSL "https://github.com/ocornut/imgui/archive/refs/tags/v$IMGUI_VERSION.zip" -o "$tmp/imgui.zip"
    extract_zip "$tmp/imgui.zip" "$tmp"
    src="$tmp/imgui-$IMGUI_VERSION"
    cp "$src"/imgui.h "$src"/imgui.cpp vendor/imgui/
    cp "$src"/imgui_draw.cpp "$src"/imgui_tables.cpp "$src"/imgui_widgets.cpp vendor/imgui/
    cp "$src"/imgui_internal.h "$src"/imconfig.h vendor/imgui/
    cp "$src"/imstb_textedit.h "$src"/imstb_rectpack.h "$src"/imstb_truetype.h vendor/imgui/
    cp "$src"/backends/imgui_impl_opengl2.h "$src"/backends/imgui_impl_opengl2.cpp vendor/imgui/backends/
    cp "$src"/LICENSE.txt vendor/imgui/
    echo "Dear ImGui installed."
}

json_vendored() {
    sed -n 's/^#define NLOHMANN_JSON_VERSION_MAJOR \([0-9]*\).*/\1/p;s/^#define NLOHMANN_JSON_VERSION_MINOR \([0-9]*\).*/\1/p;s/^#define NLOHMANN_JSON_VERSION_PATCH \([0-9]*\).*/\1/p' \
        vendor/json.hpp 2>/dev/null | paste -sd. -
}

fetch_json() {
    [ "$(json_vendored)" = "$JSON_VERSION" ] && return 0
    echo "Downloading nlohmann/json v$JSON_VERSION..."
    mkdir -p vendor
    curl -fsSL "https://github.com/nlohmann/json/releases/download/v$JSON_VERSION/json.hpp" -o vendor/json.hpp
    echo "nlohmann/json installed."
}

fetch_catch2() {
    [ "$(catch2_vendored)" = "$CATCH2_VERSION" ] && return 0
    rm -rf vendor/catch2
    echo "Downloading Catch2 v$CATCH2_VERSION (amalgamated)..."
    local tmp
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' RETURN
    mkdir -p vendor/catch2
    curl -fsSL "https://github.com/catchorg/Catch2/archive/refs/tags/v$CATCH2_VERSION.tar.gz" -o "$tmp/catch2.tar.gz"
    tar -xzf "$tmp/catch2.tar.gz" -C "$tmp"
    cp "$tmp/Catch2-$CATCH2_VERSION/extras/catch_amalgamated.hpp" vendor/catch2/
    cp "$tmp/Catch2-$CATCH2_VERSION/extras/catch_amalgamated.cpp" vendor/catch2/
    cp "$tmp/Catch2-$CATCH2_VERSION/LICENSE.txt" vendor/catch2/
    echo "Catch2 installed."
}

fetch_about() {
    [ "$(about_vendored)" = "$ABOUT_VERSION" ] && return 0
    rm -rf vendor/xp_wellys_about
    echo "Downloading xp_wellys_about v$ABOUT_VERSION..."
    local tmp src
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' RETURN
    curl -fsSL "https://github.com/rwellinger/xp_wellys_about/archive/refs/tags/v$ABOUT_VERSION.tar.gz" \
         -o "$tmp/about.tar.gz"
    tar -xzf "$tmp/about.tar.gz" -C "$tmp"
    src="$tmp/xp_wellys_about-$ABOUT_VERSION"
    mkdir -p vendor/xp_wellys_about
    cp -R "$src/src" "$src/LICENSE" "$src/VERSION.txt" vendor/xp_wellys_about/
    echo "xp_wellys_about installed."
}

fetch_sdk
fetch_imgui
fetch_json
fetch_catch2
fetch_about
