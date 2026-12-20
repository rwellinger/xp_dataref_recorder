/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <algorithm>

// Which frames become rows. Every frame at rate 0; otherwise the first frame at or past each
// period. The remainder is carried, so 10 Hz at 30 fps averages 10 rows a second instead of
// drifting to 7.5; a long stall carries at most one period, so the rows after it do not
// come in a burst.
class SampleClock
{
  public:
    explicit SampleClock(double rate_hz = 0.0) : m_period(rate_hz > 0.0 ? 1.0 / rate_hz : 0.0) {}

    bool due(double delta_seconds)
    {
        if (m_period <= 0.0)
            return true;
        m_accumulated += delta_seconds;
        if (m_accumulated < m_period)
            return false;
        m_accumulated = std::min(m_accumulated - m_period, m_period);
        return true;
    }

    void reset() { m_accumulated = 0.0; }

  private:
    double m_period      = 0.0;
    double m_accumulated = 0.0;
};
