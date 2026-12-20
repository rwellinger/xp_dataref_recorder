/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <string>
#include <vector>

// The label the pilot steps through on a button. Settable from the yoke because a combo box
// nobody reaches in flight is how a whole 206 s log once came back labelled "none".
class LabelCycle
{
  public:
    void set_values(std::vector<std::string> values)
    {
        m_values = std::move(values);
        m_index  = 0;
    }

    bool                            enabled() const { return !m_values.empty(); }
    const std::vector<std::string> &values() const { return m_values; }

    const std::string &current() const
    {
        static const std::string kNone;
        return enabled() ? m_values[m_index] : kNone;
    }

    // False when the word is not among the values; the label then stays where it is.
    bool select(const std::string &value)
    {
        for (std::size_t i = 0; i < m_values.size(); ++i)
        {
            if (m_values[i] == value)
            {
                m_index = i;
                return true;
            }
        }
        return false;
    }

    // Wraps at both ends.
    void step(int direction)
    {
        if (!enabled())
            return;
        const std::size_t count = m_values.size();
        m_index                 = (m_index + (direction >= 0 ? 1u : count - 1u)) % count;
    }

  private:
    std::vector<std::string> m_values;
    std::size_t              m_index = 0;
};
