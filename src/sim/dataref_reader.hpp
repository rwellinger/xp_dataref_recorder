/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include "config/recording_config.hpp"
#include "recording/csv_format.hpp"
#include <string>

// One configured dataref, bound to the sim. The SDK boundary of the recorder: nothing else
// touches XPLMDataRef.
//
// A dataref that cannot be found, or does not offer what the config asks for, stays
// unresolved with the reason in problem(); reading it gives an invalid value, which the CSV
// writes empty. Add-ons register datarefs when they please, so resolve() is simply called
// again until it succeeds.
class BoundDataref
{
  public:
    explicit BoundDataref(DatarefSpec spec) : m_spec(std::move(spec)) {}

    const DatarefSpec &spec() const { return m_spec; }

    // Looks the dataref up again, from scratch: an add-on that reloaded itself leaves
    // handles behind that point at a registration that is gone.
    void resolve();

    bool               resolved() const { return m_handle != nullptr; }
    const std::string &problem() const { return m_problem; }
    // The type actually read, for the window: auto says what it became.
    ValueType read_as() const { return m_read_as; }

    SampledValue read() const;

  private:
    DatarefSpec m_spec;
    void       *m_handle  = nullptr;
    ValueType   m_read_as = ValueType::Auto;
    bool        m_array   = false;
    std::string m_problem;
};
