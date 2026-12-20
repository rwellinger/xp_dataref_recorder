/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "sim/dataref_reader.hpp"

#include <XPLM/XPLMDataAccess.h>
#include <vector>

namespace
{
// Enough for every string dataref in the sim (tail number, ICAO, file names); anything longer
// is cut rather than read in pieces.
constexpr int kMaxBytes = 1024;

// XPLMDataTypeID is a signed int by the SDK's typedef; the bits are compared unsigned.
bool offers(XPLMDataTypeID types, XPLMDataTypeID wanted)
{
    return (static_cast<unsigned>(types) & static_cast<unsigned>(wanted)) != 0u;
}

// The type a dataref is read as. Auto: the most precise one it offers. Empty problem = fine.
ValueType choose_scalar(XPLMDataTypeID types, ValueType requested, std::string &problem)
{
    if (requested == ValueType::Auto)
    {
        if (offers(types, xplmType_Double))
            return ValueType::Double;
        if (offers(types, xplmType_Float))
            return ValueType::Float;
        if (offers(types, xplmType_Int))
            return ValueType::Int;
        if (offers(types, xplmType_Data))
            return ValueType::Bytes;
        problem = (offers(types, xplmType_FloatArray) || offers(types, xplmType_IntArray))
                      ? "an array: needs an \"index\""
                      : "no readable type";
        return requested;
    }
    const bool available = (requested == ValueType::Double && offers(types, xplmType_Double)) ||
                           (requested == ValueType::Float && offers(types, xplmType_Float)) ||
                           (requested == ValueType::Int && offers(types, xplmType_Int)) ||
                           (requested == ValueType::Bytes && offers(types, xplmType_Data));
    if (!available)
        problem = std::string("not readable as ") + value_type_word(requested);
    return requested;
}

ValueType choose_element(XPLMDataTypeID types, ValueType requested, std::string &problem)
{
    const bool floats = offers(types, xplmType_FloatArray);
    const bool ints   = offers(types, xplmType_IntArray);
    if (!floats && !ints)
    {
        problem = "not an array, \"index\" does not apply";
        return requested;
    }
    if (requested == ValueType::Auto || requested == ValueType::Double)
        return floats ? ValueType::Float : ValueType::Int;
    if ((requested == ValueType::Float && !floats) || (requested == ValueType::Int && !ints))
        problem = std::string("no ") + value_type_word(requested) + " array";
    return requested;
}

std::string printable(const std::vector<char> &bytes, int count)
{
    std::string text;
    for (int i = 0; i < count; ++i)
    {
        const char character = bytes[static_cast<std::size_t>(i)];
        if (character == '\0')
            break;
        // A control character would break the CSV line; UTF-8 bytes stay as they are.
        text += (static_cast<unsigned char>(character) < 0x20) ? ' ' : character;
    }
    return text;
}
} // namespace

void BoundDataref::resolve()
{
    m_handle = nullptr;
    m_problem.clear();
    m_read_as = ValueType::Auto;

    XPLMDataRef handle = XPLMFindDataRef(m_spec.dataref.c_str());
    if (!handle)
    {
        m_problem = "not found";
        return;
    }
    const XPLMDataTypeID types = XPLMGetDataRefTypes(handle);
    m_array                    = m_spec.index >= 0;
    std::string problem;
    m_read_as = m_array ? choose_element(types, m_spec.type, problem) : choose_scalar(types, m_spec.type, problem);
    if (!problem.empty())
    {
        m_problem = problem;
        return;
    }
    m_handle = handle;
}

SampledValue BoundDataref::read() const
{
    if (!m_handle)
        return SampledValue::none();
    auto handle = static_cast<XPLMDataRef>(m_handle);

    if (m_array)
    {
        if (m_read_as == ValueType::Int)
        {
            int value = 0;
            return XPLMGetDatavi(handle, &value, m_spec.index, 1) == 1 ? SampledValue::of_number(value, true)
                                                                       : SampledValue::none();
        }
        float value = 0.f;
        return XPLMGetDatavf(handle, &value, m_spec.index, 1) == 1 ? SampledValue::of_number(value, false)
                                                                   : SampledValue::none();
    }

    switch (m_read_as)
    {
    case ValueType::Double:
        return SampledValue::of_number(XPLMGetDatad(handle), false);
    case ValueType::Float:
        return SampledValue::of_number(XPLMGetDataf(handle), false);
    case ValueType::Int:
        return SampledValue::of_number(XPLMGetDatai(handle), true);
    case ValueType::Bytes:
    {
        std::vector<char> bytes(kMaxBytes, '\0');
        const int         count = XPLMGetDatab(handle, bytes.data(), 0, kMaxBytes);
        return SampledValue::of_text(printable(bytes, count));
    }
    case ValueType::Auto:
        break;
    }
    return SampledValue::none();
}
