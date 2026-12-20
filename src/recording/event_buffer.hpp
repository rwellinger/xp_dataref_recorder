/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <string>

// The events that arrived since the last row. Appended, not replaced: several things do
// happen in one frame (a reposition switches three things off and then notes itself), and
// the one that survived used to be whichever came last. Written with the next row, because
// an event line carries the full state like any other, and the state belongs to a frame.
class EventBuffer
{
  public:
    void add(const std::string &event)
    {
        std::string flat = event;
        // One event, one field: a line break would end the CSV row in the middle.
        for (char &character : flat)
        {
            if (character == '\n' || character == '\r')
                character = ' ';
        }
        if (flat.empty())
            return;
        m_pending = m_pending.empty() ? flat : m_pending + "; " + flat;
    }

    std::string take()
    {
        std::string taken = std::move(m_pending);
        m_pending.clear();
        return taken;
    }

    void clear() { m_pending.clear(); }
    bool empty() const { return m_pending.empty(); }

  private:
    std::string m_pending;
};
