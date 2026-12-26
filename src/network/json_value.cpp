#include "rej/network/json_value.hpp"

#include <stdexcept>
#include <utility>

namespace rej {

JsonValue::JsonValue()
    : type_(JsonType::Null)
{
}

JsonValue::JsonValue(bool value)
    : type_(JsonType::Boolean),
      boolean_value_(value)
{
}

JsonValue::JsonValue(double value)
    : type_(JsonType::Number),
      number_value_(value)
{
}

JsonValue::JsonValue(const std::string& value)
    : type_(JsonType::String),
      string_value_(value)
{
}

JsonValue::JsonValue(const Array& value)
    : type_(JsonType::Array),
      array_value_(value)
{
}

JsonValue::JsonValue(const Object& value)
    : type_(JsonType::Object),
      object_value_(value)
{
}

JsonType JsonValue::type() const
{
    return type_;
}

bool JsonValue::is_null() const
{
    return type_ == JsonType::Null;
}

bool JsonValue::is_boolean() const
{
    return type_ == JsonType::Boolean;
}

bool JsonValue::is_number() const
{
    return type_ == JsonType::Number;
}

bool JsonValue::is_string() const
{
    return type_ == JsonType::String;
}

bool JsonValue::is_array() const
{
    return type_ == JsonType::Array;
}

bool JsonValue::is_object() const
{
    return type_ == JsonType::Object;
}

bool JsonValue::as_boolean() const
{
    if (!is_boolean())
        throw std::runtime_error("JSON value is not a boolean.");

    return boolean_value_;
}

double JsonValue::as_number() const
{
    if (!is_number())
        throw std::runtime_error("JSON value is not a number.");

    return number_value_;
}

const std::string& JsonValue::as_string() const
{
    if (!is_string())
        throw std::runtime_error("JSON value is not a string.");

    return string_value_;
}

const JsonValue::Array& JsonValue::as_array() const
{
    if (!is_array())
        throw std::runtime_error("JSON value is not an array.");

    return array_value_;
}

const JsonValue::Object& JsonValue::as_object() const
{
    if (!is_object())
        throw std::runtime_error("JSON value is not an object.");

    return object_value_;
}

bool JsonValue::contains(const std::string& key) const
{
    if (!is_object())
        return false;

    return object_value_.find(key) != object_value_.end();
}

const JsonValue& JsonValue::operator[](const std::string& key) const
{
    if (!is_object())
        throw std::runtime_error("JSON value is not an object.");

    auto iterator = object_value_.find(key);

    if (iterator == object_value_.end())
        throw std::runtime_error("JSON object key not found.");

    return iterator->second;
}

const JsonValue& JsonValue::operator[](std::size_t index) const
{
    if (!is_array())
        throw std::runtime_error("JSON value is not an array.");

    if (index >= array_value_.size())
        throw std::out_of_range("JSON array index out of range.");

    return array_value_[index];
}

}