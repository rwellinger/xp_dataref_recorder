/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "ui/plugin_window.hpp"

#include "ui/theme.hpp"
#include <XPLM/XPLMDisplay.h>
#include <XPLM/XPLMGraphics.h>
#include <XPLM/XPLMProcessing.h>
#include <backends/imgui_impl_opengl2.h>
#include <imgui.h>
#if defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif
#include <algorithm>

namespace
{
struct ScreenBounds
{
    int left = 0, top = 0, right = 0, bottom = 0;
    int width() const { return right - left; }
    int height() const { return top - bottom; }
};

ScreenBounds screen_bounds()
{
    ScreenBounds bounds;
    XPLMGetScreenBoundsGlobal(&bounds.left, &bounds.top, &bounds.right, &bounds.bottom);
    return bounds;
}

PluginWindow *owner_of(XPLMWindowID window) { return static_cast<PluginWindow *>(XPLMGetWindowRefCon(window)); }

void DrawCallback(XPLMWindowID window, void *)
{
    if (PluginWindow *owner = owner_of(window))
        owner->draw_frame();
}

// X-Plane reports mouse positions in global boxels; ImGui expects them relative to its
// display origin, which is the screen's top-left corner.
void feed_mouse(int x, int y)
{
    const ScreenBounds screen = screen_bounds();
    ImGui::GetIO().AddMousePosEvent(static_cast<float>(x - screen.left), static_cast<float>(screen.top - y));
}

int MouseCallback(XPLMWindowID window, int x, int y, XPLMMouseStatus status, void *)
{
    if (PluginWindow *owner = owner_of(window))
        (void)owner;
    feed_mouse(x, y);
    if (status == xplm_MouseDown)
        ImGui::GetIO().AddMouseButtonEvent(0, true);
    if (status == xplm_MouseUp)
        ImGui::GetIO().AddMouseButtonEvent(0, false);
    return 1;
}

int ScrollCallback(XPLMWindowID, int x, int y, int, int clicks, void *)
{
    feed_mouse(x, y);
    ImGui::GetIO().AddMouseWheelEvent(0.f, static_cast<float>(clicks));
    return 1;
}

XPLMCursorStatus CursorCallback(XPLMWindowID, int x, int y, void *)
{
    feed_mouse(x, y);
    return xplm_CursorDefault;
}

void KeyCallback(XPLMWindowID, char, XPLMKeyFlags, char, void *, int) {}
} // namespace

void PluginWindow::create(const std::string &title, const std::string &id, int width, int height,
                          const WindowGeometry &saved, float ui_scale, DrawContents draw, int bottom_margin)
{
    m_id       = id;
    m_draw     = std::move(draw);
    m_ui_scale = ui_scale;

    IMGUI_CHECKVERSION();
    ImGuiContext *context = ImGui::CreateContext();
    m_context             = context;
    ImGui::SetCurrentContext(context);

    ImGuiIO &io    = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    // ImGui declares its flag words as `typedef int` (imgui.h:247, :268), so every
    // combination of them is a signed bitwise operation by that library's design. Casting
    // to unsigned here would be undone by the very next call, which takes an int again —
    // noise in exchange for nothing. Suppressed where it happens rather than switched off
    // for the whole file, so a signed bit operation in our OWN arithmetic still fails.
    // NOLINTNEXTLINE(bugprone-signed-bitwise)
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    Theme::apply(ImGui::GetStyle());
    ImGui::GetStyle().FontScaleMain = m_ui_scale;
    // Named, not left to AddFontDefault(): that picks the bitmap or the vector font from the
    // text size and the screen's scale at the first frame, so two rigs, or one rig started at
    // another text size, drew different fonts. The vector one stays sharp at every step.
    io.Fonts->AddFontDefaultVector();

    ImGui_ImplOpenGL2_Init();
    m_last_frame = XPLMGetElapsedTime();

    const ScreenBounds screen = screen_bounds();

    XPLMCreateWindow_t params = {};
    params.structSize         = sizeof(params);
    if (saved.valid && saved.right > saved.left && saved.top > saved.bottom)
    {
        params.left   = saved.left;
        params.top    = saved.top;
        params.right  = saved.right;
        params.bottom = saved.bottom;
    }
    else
    {
        params.right  = screen.right - 30;
        params.left   = params.right - width;
        params.bottom = screen.bottom + bottom_margin;
        params.top    = params.bottom + std::min(height, screen.height() - 80);
    }
    params.visible                  = 0;
    params.refcon                   = this;
    params.drawWindowFunc           = DrawCallback;
    params.handleMouseClickFunc     = MouseCallback;
    params.handleRightClickFunc     = MouseCallback;
    params.handleMouseWheelFunc     = ScrollCallback;
    params.handleKeyFunc            = KeyCallback;
    params.handleCursorFunc         = CursorCallback;
    params.layer                    = xplm_WindowLayerFloatingWindows;
    params.decorateAsFloatingWindow = xplm_WindowDecorationRoundRectangle;

    m_window = XPLMCreateWindowEx(&params);
    if (m_window)
    {
        XPLMSetWindowResizingLimits(static_cast<XPLMWindowID>(m_window), 200, 150, 900, 1200);
        XPLMSetWindowTitle(static_cast<XPLMWindowID>(m_window), title.c_str());
    }
}

void PluginWindow::destroy()
{
    // Order matters, and so does clearing the pointers first.
    //
    // Hide before destroying: a visible window can still be asked to draw during
    // teardown, and the draw callback would then run against half-released state.
    // Clearing m_context before the ImGui teardown makes draw_frame() a no-op even if
    // X-Plane calls it once more while this is running.
    void *context = m_context;
    m_context     = nullptr;

    if (m_window)
    {
        XPLMWindowID window = static_cast<XPLMWindowID>(m_window);
        m_window            = nullptr;
        XPLMSetWindowIsVisible(window, 0);
        XPLMDestroyWindow(window);
    }

    if (context)
    {
        ImGui::SetCurrentContext(static_cast<ImGuiContext *>(context));
        ImGui_ImplOpenGL2_Shutdown();
        ImGui::DestroyContext(static_cast<ImGuiContext *>(context));
        // Leaving a destroyed context current is a dangling pointer for anything that
        // touches ImGui afterwards.
        ImGui::SetCurrentContext(nullptr);
    }
}

void PluginWindow::apply_geometry(const WindowGeometry &geometry)
{
    if (!m_window || !geometry.valid || geometry.right <= geometry.left || geometry.top <= geometry.bottom)
        return;

    XPLMSetWindowGeometry(static_cast<XPLMWindowID>(m_window), geometry.left, geometry.top, geometry.right,
                          geometry.bottom);
    m_geometry = geometry;
}

void PluginWindow::toggle() { set_visible(!is_visible()); }

void PluginWindow::set_visible(bool visible)
{
    if (!m_window)
        return;
    XPLMSetWindowIsVisible(static_cast<XPLMWindowID>(m_window), visible ? 1 : 0);
    // A hidden window stops drawing, so this is the last chance to record its state.
    capture_geometry();
    m_geometry.visible = visible;
}

bool PluginWindow::is_visible() const
{
    return m_window && XPLMGetWindowIsVisible(static_cast<XPLMWindowID>(m_window));
}

void PluginWindow::sync_visibility()
{
    if (m_window)
        m_geometry.visible = is_visible();
}

void PluginWindow::set_ui_scale(float scale)
{
    // Records the wish and nothing more. Applying it here meant calling
    // ImGui::SetCurrentContext on *this* window while another window's frame was still
    // being drawn — the caller is the settings window, and every window owns its own
    // context. The context stayed switched, the rest of the caller's frame drew into a
    // stranger, and End() found no matching Begin(). A reliable crash, triggered by
    // every mouse movement over a scale slider.
    //
    // draw_frame() applies it, where this window's context is the current one by
    // construction.
    m_ui_scale = scale;
}

void PluginWindow::capture_geometry()
{
    if (!m_window)
        return;
    XPLMGetWindowGeometry(static_cast<XPLMWindowID>(m_window), &m_geometry.left, &m_geometry.top, &m_geometry.right,
                          &m_geometry.bottom);
    m_geometry.visible = is_visible();
    m_geometry.valid   = true;
}

void PluginWindow::draw_frame()
{
    if (!m_context || !m_draw)
        return;
    ImGui::SetCurrentContext(static_cast<ImGuiContext *>(m_context));
    // Whatever set_ui_scale was told since the last frame takes effect here, on our own
    // context and between frames rather than in the middle of somebody else's.
    ImGui::GetStyle().FontScaleMain = m_ui_scale;

    const ScreenBounds screen = screen_bounds();
    if (screen.width() <= 0 || screen.height() <= 0)
        return;

    capture_geometry();
    const int left   = m_geometry.left;
    const int top    = m_geometry.top;
    const int right  = m_geometry.right;
    const int bottom = m_geometry.bottom;

    GLint previous_viewport[4];
    glGetIntegerv(GL_VIEWPORT, previous_viewport);
    glPushAttrib(GL_TRANSFORM_BIT | GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_SCISSOR_BIT |
                 GL_TEXTURE_BIT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // The framebuffer may be larger than the logical screen (Retina) or differ from it
    // entirely (Linux Vulkan-to-OpenGL layer), so the real viewport is read back.
    glViewport(0, 0, previous_viewport[2], previous_viewport[3]);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, screen.width(), screen.height(), 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    ImGuiIO    &io             = ImGui::GetIO();
    const float now            = XPLMGetElapsedTime();
    io.DeltaTime               = std::max(now - m_last_frame, 0.001f);
    m_last_frame               = now;
    io.DisplaySize             = ImVec2(static_cast<float>(screen.width()), static_cast<float>(screen.height()));
    io.DisplayFramebufferScale = ImVec2(static_cast<float>(previous_viewport[2]) / static_cast<float>(screen.width()),
                                        static_cast<float>(previous_viewport[3]) / static_cast<float>(screen.height()));

    ImGui_ImplOpenGL2_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(static_cast<float>(left - screen.left), static_cast<float>(screen.top - top)),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(right - left), static_cast<float>(top - bottom)),
                             ImGuiCond_Always);

    // Signed by ImGui's own typedef — see the note in init().
    // NOLINTNEXTLINE(bugprone-signed-bitwise)
    constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                       ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground |
                                       ImGuiWindowFlags_NoBringToFrontOnFocus;
    if (ImGui::Begin(m_id.c_str(), nullptr, flags))
        m_draw();
    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
    glViewport(previous_viewport[0], previous_viewport[1], previous_viewport[2], previous_viewport[3]);
}
