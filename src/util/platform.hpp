/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

// The operating system and processor this build runs on, for the log's "# os" (#91). Fixed
// at compile time, which is exact rather than approximate: a Windows build only ever runs on
// Windows. Not the rig name, which the pilot types and a tester may leave as it was.
constexpr const char *platform_name()
{
#if defined(_WIN32)
#if defined(_M_ARM64)
    return "windows arm64";
#else
    return "windows x86_64";
#endif
#elif defined(__APPLE__)
#if defined(__aarch64__)
    return "macos arm64";
#else
    return "macos x86_64";
#endif
#elif defined(__linux__)
#if defined(__aarch64__)
    return "linux arm64";
#else
    return "linux x86_64";
#endif
#else
    return "unknown";
#endif
}
