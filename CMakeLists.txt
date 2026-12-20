cmake_minimum_required(VERSION 3.21)
project(xp_dataref_recorder CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_TESTS "Build unit tests" ON)
option(DATAREF_RECORDER_SANITIZE "Enable ASan + UBSan on the unit tests" OFF)

if(DATAREF_RECORDER_SANITIZE)
    set(DATAREF_RECORDER_SANITIZER_FLAGS
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
        -fno-sanitize-recover=all
    )
endif()

if(APPLE)
    # Universal Binary: native arm64 + x86_64 via Rosetta. `make lint` passes arm64 only.
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
    endif()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0")
endif()

# ── Dear ImGui (fetched by tools/fetch_dependencies.sh into vendor/imgui) ────────
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/vendor/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp
)
add_compile_definitions(IMGUI_DISABLE_OBSOLETE_FUNCTIONS)

# ── xp_wellys_about: the "About" page shared by all of thWelly's plugins ────────
set(ABOUT_DIR ${CMAKE_SOURCE_DIR}/vendor/xp_wellys_about)
set(ABOUT_SOURCES
    ${ABOUT_DIR}/src/about_view.cpp
    ${ABOUT_DIR}/src/about_photo.cpp
)

# ── Plugin target ──────────────────────────────────────────────────────────────
add_library(xp_dataref_recorder MODULE
    src/config/config_library.cpp
    src/config/recording_config.cpp
    src/recording/csv_format.cpp
    src/recording/recorder.cpp
    src/settings/recorder_settings_store.cpp
    src/settings/recorder_settings_text.cpp
    src/sim/dataref_reader.cpp
    src/sim/sim_preferences.cpp
    src/util/preferences_text.cpp
    src/ui/about_window.cpp
    src/ui/plugin_window.cpp
    src/ui/recorder_window.cpp
    src/ui/screen_message.cpp
    src/ui/theme.cpp
    src/main.cpp
    ${IMGUI_SOURCES}
    ${ABOUT_SOURCES}
)

# src/ is the include root: headers are reached as "<module>/<name>.hpp".
target_include_directories(xp_dataref_recorder PRIVATE ${CMAKE_SOURCE_DIR}/src)

# External deps as SYSTEM so compiler warnings and clang-tidy skip them.
target_include_directories(xp_dataref_recorder SYSTEM PRIVATE
    ${CMAKE_SOURCE_DIR}/sdk
    ${CMAKE_SOURCE_DIR}/sdk/XPLM
    ${CMAKE_SOURCE_DIR}/sdk/XPWidgets
    ${CMAKE_SOURCE_DIR}/vendor
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${ABOUT_DIR}/src
)

file(READ "${CMAKE_SOURCE_DIR}/VERSION.txt" DATAREF_RECORDER_VERSION)
string(STRIP "${DATAREF_RECORDER_VERSION}" DATAREF_RECORDER_VERSION)
if(NOT RELEASE)
    set(DATAREF_RECORDER_VERSION "SNAPSHOT")
endif()

set_target_properties(xp_dataref_recorder PROPERTIES
    OUTPUT_NAME "xp_dataref_recorder"
    SUFFIX      ".xpl"
    PREFIX      ""
)

# ── Platform-specific compile definitions, flags, and libraries ────────────────
set(XPLM_DEFINITIONS XPLM200=1 XPLM210=1 XPLM300=1 XPLM301=1 XPLM302=1 XPLM303=1 XPLM400=1)
if(APPLE)
    target_compile_definitions(xp_dataref_recorder PRIVATE
        APL=1 IBM=0 LIN=0 ${XPLM_DEFINITIONS}
        GL_SILENCE_DEPRECATION=  # empty, matching ImGui's own #define
        XP_DATAREF_RECORDER_VERSION="${DATAREF_RECORDER_VERSION}"
    )
    target_compile_options(xp_dataref_recorder PRIVATE -Wall -Wextra -Wno-unused-parameter -fvisibility=hidden)
    set(SDK_MAC_LIBS "${CMAKE_SOURCE_DIR}/sdk/Libraries/Mac")
    target_link_libraries(xp_dataref_recorder PRIVATE
        "${SDK_MAC_LIBS}/XPLM.framework/Versions/Current/XPLM"
        "${SDK_MAC_LIBS}/XPWidgets.framework/Versions/Current/XPWidgets"
        "-framework OpenGL"
    )
elseif(UNIX)
    target_compile_definitions(xp_dataref_recorder PRIVATE
        APL=0 IBM=0 LIN=1 ${XPLM_DEFINITIONS}
        XP_DATAREF_RECORDER_VERSION="${DATAREF_RECORDER_VERSION}"
    )
    target_compile_options(xp_dataref_recorder PRIVATE -Wall -Wextra -Wno-unused-parameter -fvisibility=hidden)
    find_package(OpenGL REQUIRED)
    target_link_libraries(xp_dataref_recorder PRIVATE OpenGL::GL)
elseif(WIN32)
    target_compile_definitions(xp_dataref_recorder PRIVATE
        APL=0 IBM=1 LIN=0 ${XPLM_DEFINITIONS}
        WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES
        XP_DATAREF_RECORDER_VERSION="${DATAREF_RECORDER_VERSION}"
    )
    target_compile_options(xp_dataref_recorder PRIVATE /W3)
    set_target_properties(xp_dataref_recorder PROPERTIES
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
    target_link_libraries(xp_dataref_recorder PRIVATE
        "${CMAKE_SOURCE_DIR}/sdk/Libraries/Win/XPLM_64.lib"
        "${CMAKE_SOURCE_DIR}/sdk/Libraries/Win/XPWidgets_64.lib"
        opengl32
    )
endif()

if(BUILD_TESTS)
    add_subdirectory(tests)
endif()
