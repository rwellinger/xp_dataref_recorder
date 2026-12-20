/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "config/recording_config.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <json.hpp>
#include <set>

using Json = nlohmann::json;

namespace
{
constexpr int kMaxPrecision = 9;

class Errors
{
  public:
    explicit Errors(std::vector<std::string> &target) : m_target(target) {}
    void add(const std::string &where, const std::string &what) { m_target.push_back(where + ": " + what); }

  private:
    std::vector<std::string> &m_target;
};

// "comment" is accepted everywhere: a config written for a question should be able to say
// which question, next to the dataref it concerns.
void reject_unknown_keys(const Json &object, std::initializer_list<const char *> known, const std::string &where,
                         Errors &errors)
{
    for (auto item = object.begin(); item != object.end(); ++item)
    {
        if (item.key() == "comment")
            continue;
        const bool listed = std::any_of(known.begin(), known.end(), [&](const char *key) { return item.key() == key; });
        if (!listed)
            errors.add(where, "unknown key \"" + item.key() + "\"");
    }
}

bool read_string(const Json &object, const char *key, std::string &target, const std::string &where, Errors &errors)
{
    if (!object.contains(key))
        return false;
    if (!object[key].is_string())
    {
        errors.add(where, std::string("\"") + key + "\" must be a string");
        return false;
    }
    target = object[key].get<std::string>();
    return true;
}

bool read_int(const Json &object, const char *key, int &target, const std::string &where, Errors &errors)
{
    if (!object.contains(key))
        return false;
    if (!object[key].is_number_integer())
    {
        errors.add(where, std::string("\"") + key + "\" must be a whole number");
        return false;
    }
    target = object[key].get<int>();
    return true;
}

// A name that ends up in a CSV header or a file name: nothing that needs quoting there.
bool is_plain_name(const std::string &name)
{
    if (name.empty())
        return false;
    return std::all_of(name.begin(), name.end(),
                       [](char character)
                       {
                           return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                                  (character >= '0' && character <= '9') || character == '_' || character == '-' ||
                                  character == '.';
                       });
}

bool parse_type(const std::string &word, ValueType &type)
{
    for (ValueType candidate : {ValueType::Auto, ValueType::Int, ValueType::Float, ValueType::Double, ValueType::Bytes})
    {
        if (word == value_type_word(candidate))
        {
            type = candidate;
            return true;
        }
    }
    return false;
}

DatarefSpec parse_dataref(const Json &object, const char *name_key, const std::string &where, Errors &errors)
{
    DatarefSpec spec;
    if (!object.is_object())
    {
        errors.add(where, "must be an object");
        return spec;
    }
    reject_unknown_keys(object, {name_key, "dataref", "index", "precision", "type"}, where, errors);

    if (!read_string(object, name_key, spec.name, where, errors))
        errors.add(where, std::string("\"") + name_key + "\" is missing");
    else if (!is_plain_name(spec.name))
        errors.add(where, "\"" + spec.name + "\" is not a plain name (letters, digits, _ - .)");

    if (!read_string(object, "dataref", spec.dataref, where, errors) || spec.dataref.empty())
        errors.add(where, "\"dataref\" is missing");

    if (read_int(object, "index", spec.index, where, errors) && spec.index < 0)
        errors.add(where, "\"index\" must not be negative");

    if (read_int(object, "precision", spec.precision, where, errors) &&
        (spec.precision < 0 || spec.precision > kMaxPrecision))
        errors.add(where, "\"precision\" must be 0 to " + std::to_string(kMaxPrecision));

    std::string type_word;
    if (read_string(object, "type", type_word, where, errors) && !parse_type(type_word, spec.type))
        errors.add(where, "\"type\" must be auto, int, float, double or bytes");
    if (spec.type == ValueType::Bytes && spec.index >= 0)
        errors.add(where, "a bytes dataref is read whole, \"index\" does not apply");
    return spec;
}

std::vector<DatarefSpec> parse_list(const Json &root, const char *list_key, const char *name_key, Errors &errors)
{
    std::vector<DatarefSpec> list;
    if (!root.contains(list_key))
        return list;
    if (!root[list_key].is_array())
    {
        errors.add(list_key, "must be an array");
        return list;
    }
    std::size_t position = 0;
    for (const Json &item : root[list_key])
    {
        const std::string where = std::string(list_key) + "[" + std::to_string(position++) + "]";
        list.push_back(parse_dataref(item, name_key, where, errors));
    }
    return list;
}

LabelSpec parse_labels(const Json &root, Errors &errors)
{
    LabelSpec labels;
    if (!root.contains("labels"))
        return labels;
    const Json &object = root["labels"];
    if (!object.is_object())
    {
        errors.add("labels", "must be an object");
        return labels;
    }
    reject_unknown_keys(object, {"column", "values"}, "labels", errors);
    if (read_string(object, "column", labels.column, "labels", errors) && !is_plain_name(labels.column))
        errors.add("labels", "\"" + labels.column + "\" is not a plain name");

    if (!object.contains("values") || !object["values"].is_array() || object["values"].empty())
    {
        errors.add("labels", "\"values\" must be a non-empty array of words");
        return labels;
    }
    for (const Json &value : object["values"])
    {
        if (!value.is_string() || value.get<std::string>().empty())
        {
            errors.add("labels", "every value must be a non-empty string");
            continue;
        }
        labels.values.push_back(value.get<std::string>());
    }
    return labels;
}

void check_unique(const RecordingConfig &config, Errors &errors)
{
    std::set<std::string> seen;
    for (const std::string &name : all_column_names(config))
    {
        if (!seen.insert(name).second)
            errors.add("columns", "\"" + name + "\" appears twice (the built-in columns count)");
    }
    std::set<std::string> keys;
    for (const DatarefSpec &item : config.metadata)
    {
        if (!keys.insert(item.name).second)
            errors.add("metadata", "\"" + item.name + "\" appears twice");
    }
}
} // namespace

const char *value_type_word(ValueType type)
{
    switch (type)
    {
    case ValueType::Auto:
        return "auto";
    case ValueType::Int:
        return "int";
    case ValueType::Float:
        return "float";
    case ValueType::Double:
        return "double";
    case ValueType::Bytes:
        return "bytes";
    }
    return "auto";
}

ConfigParseResult parse_recording_config(const std::string &json_text, const std::string &fallback_name)
{
    ConfigParseResult result;
    Errors            errors(result.errors);

    // Comments allowed: a config is written by hand as often as not.
    const Json root = Json::parse(json_text, nullptr, false, true);
    if (root.is_discarded())
    {
        errors.add("file", "not valid JSON");
        return result;
    }
    if (!root.is_object())
    {
        errors.add("file", "the top level must be an object");
        return result;
    }
    reject_unknown_keys(root, {"name", "description", "file_prefix", "rate_hz", "labels", "metadata", "columns"},
                        "file", errors);

    RecordingConfig &config = result.config;
    config.name             = fallback_name;
    read_string(root, "name", config.name, "name", errors);
    if (!is_plain_name(config.name))
        errors.add("name", "\"" + config.name + "\" is not a plain name (letters, digits, _ - .)");
    read_string(root, "description", config.description, "description", errors);
    config.file_prefix = config.name;
    if (read_string(root, "file_prefix", config.file_prefix, "file_prefix", errors) &&
        !is_plain_name(config.file_prefix))
        errors.add("file_prefix", "\"" + config.file_prefix + "\" is not a plain name");

    if (root.contains("rate_hz"))
    {
        if (!root["rate_hz"].is_number() || !std::isfinite(root["rate_hz"].get<double>()) ||
            root["rate_hz"].get<double>() < 0.0)
            errors.add("rate_hz", "must be a number, 0 or more (0 = every frame)");
        else
            config.rate_hz = root["rate_hz"].get<double>();
    }

    config.labels   = parse_labels(root, errors);
    config.metadata = parse_list(root, "metadata", "key", errors);
    config.columns  = parse_list(root, "columns", "column", errors);
    if (config.columns.empty())
        errors.add("columns", "at least one column is needed");

    check_unique(config, errors);
    return result;
}

std::vector<std::string> all_column_names(const RecordingConfig &config)
{
    std::vector<std::string> names(std::begin(kBuiltInColumns), std::end(kBuiltInColumns));
    if (config.labels.enabled())
        names.push_back(config.labels.column);
    for (const DatarefSpec &column : config.columns)
        names.push_back(column.name);
    return names;
}
