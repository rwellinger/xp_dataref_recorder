#pragma once

#include "settings/recorder_settings.hpp"
#include <functional>
#include <string>

// An X-Plane window with an ImGui context, reduced to what a caller has to care
// about: a title, a size, and a function that draws the contents.
//
// Deliberately NOT called ImGuiWindow. ImGui declares a struct of that name in
// imgui_internal.h, also in the global namespace, so both classes mangle to the same
// destructor symbol. The linker then keeps ImGui's and drops ours, and every static
// instance here is torn down by a destructor written for a completely different layout
// — which frees a pointer that was never allocated and aborts the process while dyld
// unloads the plugin. That was the shutdown crash: XPluginStop ran to completion, the
// crash came afterwards in __cxa_finalize_ranges.
//
// The GL state handling, the coordinate mapping between X-Plane boxels and ImGui, and
// the input forwarding are identical for every window in this plugin — they belong
// here once rather than in each window module.
class PluginWindow
{
  public:
    using DrawContents = std::function<void()>;

    // title: shown in X-Plane's own window bar. id: the ImGui identity, kept stable
    // across renames so window state is not lost when a label is reworded.
    // Without a saved geometry the window sits in the bottom-right corner, `bottom_margin`
    // boxels up from the screen's lower edge.
    void create(const std::string &title, const std::string &id, int width, int height, const WindowGeometry &saved,
                float ui_scale, DrawContents draw, int bottom_margin = 40);
    void destroy();

    void toggle();
    void set_visible(bool visible);
    bool is_visible() const;

    // Copies the window's current visibility into the cached geometry. Needed because the
    // cache is only refreshed by set_visible() and by draw_frame(), and X-Plane's own close
    // box goes through neither: the pilot closes the window, draw_frame() stops running,
    // and the cache goes on saying "visible" until stop() writes it to layout.cfg — which
    // reopens the window on the next start, with nothing having been open at shutdown.
    //
    // Shutdown cannot simply ask the SDK instead; querying window state there trips an
    // internal assert. So the answer is kept fresh while the sim is running.
    void sync_visibility();

    void set_ui_scale(float scale);

    // Last known geometry, for persisting across sessions.
    //
    // Deliberately cached rather than queried on demand: asking the SDK for window
    // state during XPluginStop trips an internal assert, because X-Plane is already
    // tearing its window management down at that point.
    WindowGeometry geometry() const { return m_geometry; }

    // Refreshes the cache. Only valid while the plugin is running.
    void capture_geometry();

    // Moves the window to a remembered position. Used when the aircraft changes: the
    // free space in a cockpit is on the side the pilot does not occupy, and that is not
    // the same helicopter to helicopter.
    void apply_geometry(const WindowGeometry &geometry);

    void draw_frame();

  private:
    void          *m_window     = nullptr;
    void          *m_context    = nullptr;
    float          m_last_frame = 0.f;
    float          m_ui_scale   = 0.85f;
    std::string    m_id;
    WindowGeometry m_geometry;
    DrawContents   m_draw;
};
