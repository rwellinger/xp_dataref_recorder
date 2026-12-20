# Standalone test executable. Never links the X-Plane SDK: the SDK-free translation units of
# the plugin are compiled in here, so the tests exercise the production code.

set(CATCH2_DIR ${CMAKE_SOURCE_DIR}/vendor/catch2)

add_executable(xp_dataref_recorder_tests
    ${CATCH2_DIR}/catch_amalgamated.cpp
    ${CMAKE_SOURCE_DIR}/src/config/config_library.cpp
    ${CMAKE_SOURCE_DIR}/src/config/recording_config.cpp
    ${CMAKE_SOURCE_DIR}/src/recording/csv_format.cpp
    ${CMAKE_SOURCE_DIR}/src/settings/recorder_settings_text.cpp
    ${CMAKE_SOURCE_DIR}/src/util/preferences_text.cpp
    test_recording_config.cpp
    test_config_library.cpp
    test_csv_format.cpp
    test_event_buffer.cpp
    test_sample_clock.cpp
    test_label_cycle.cpp
    test_recorder_settings.cpp
    test_preferences_text.cpp
    test_shipped_configs.cpp
)

target_include_directories(xp_dataref_recorder_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_include_directories(xp_dataref_recorder_tests SYSTEM PRIVATE ${CATCH2_DIR} ${CMAKE_SOURCE_DIR}/vendor)
target_compile_definitions(xp_dataref_recorder_tests PRIVATE
    XP_DATAREF_RECORDER_CONFIG_DIR="${CMAKE_SOURCE_DIR}/configs"
)

if(MSVC)
    target_compile_options(xp_dataref_recorder_tests PRIVATE /W3)
    set_target_properties(xp_dataref_recorder_tests PROPERTIES
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
else()
    target_compile_options(xp_dataref_recorder_tests PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

if(DATAREF_RECORDER_SANITIZE)
    target_compile_options(xp_dataref_recorder_tests PRIVATE ${DATAREF_RECORDER_SANITIZER_FLAGS} -O1 -g)
    target_link_options(xp_dataref_recorder_tests PRIVATE ${DATAREF_RECORDER_SANITIZER_FLAGS})
endif()

if(APPLE)
    set_target_properties(xp_dataref_recorder_tests PROPERTIES OSX_ARCHITECTURES "${CMAKE_HOST_SYSTEM_PROCESSOR}")
endif()

set_target_properties(xp_dataref_recorder_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
