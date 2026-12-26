#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace rej {

enum class JsonType
{
    Null,
    Boolean,
    Number,
    String,
    Array,
    Object
};

class JsonValue
{
public:
    using Array = std::vector<JsonValue>;
    using Object = std::unordered_map<std::string, JsonValue>;

    JsonValue();

    explicit JsonValue(bool value);
    explicit JsonValue(double value);
    explicit JsonValue(const std::string& value);

    explicit JsonValue(const Array& value);
    explicit JsonValue(const Object& value);

    JsonType type() const;

    bool is_null() const;
    bool is_boolean() const;
    bool is_number() const;
    bool is_string() const;
    bool is_array() const;
    bool is_object() const;

    bool as_boolean() const;
    double as_number() const;
    const std::string& as_string() const;

    const Array& as_array() const;
    const Object& as_object() const;

    bool contains(const std::string& key) const;

    const JsonValue& operator[](const std::string& key) const;
    const JsonValue& operator[](std::size_t index) const;

private:
    JsonType type_;

    bool boolean_value_ = false;
    double number_value_ = 0.0;

    std::string string_value_;

    Array array_value_;
    Object object_value_;
};

}