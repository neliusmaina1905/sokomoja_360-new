#pragma once
#include "sokomoja/errors.hpp"
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace sokomoja {

class JsonValue {
public:
    using array_type = std::vector<JsonValue>;
    using object_type = std::map<std::string, JsonValue>;
    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue();
    JsonValue(std::nullptr_t);
    JsonValue(bool value);
    JsonValue(double value);
    JsonValue(std::string value);
    JsonValue(const char* value);
    JsonValue(array_type value);
    JsonValue(object_type value);

    Type type() const;
    bool isNull() const;
    bool isBool() const;
    bool isNumber() const;
    bool isString() const;
    bool isArray() const;
    bool isObject() const;

    bool asBool(bool fallback = false) const;
    double asNumber(double fallback = 0.0) const;
    std::string asString(std::string fallback = {}) const;
    const array_type& asArray() const;
    const object_type& asObject() const;
    array_type& asArray();
    object_type& asObject();

    bool contains(const std::string& key) const;
    const JsonValue& at(const std::string& key) const;
    const JsonValue& operator[](const std::string& key) const;
    JsonValue& operator[](const std::string& key);

private:
    Type type_{Type::Null};
    bool bool_{false};
    double number_{0.0};
    std::string string_;
    array_type array_;
    object_type object_;
};

JsonValue parseJson(std::string_view input);
std::optional<JsonValue> tryParseJson(std::string_view input, std::string* error = nullptr);
std::string dumpJson(const JsonValue& value, int indent = -1);

class JsonStore {
public:
    explicit JsonStore(std::filesystem::path basePath);
    JsonValue read(const std::filesystem::path& relativePath) const;
    void write(const std::filesystem::path& relativePath, const JsonValue& value) const;
    std::vector<JsonValue> readArray(const std::filesystem::path& relativePath) const;
    std::filesystem::path resolve(const std::filesystem::path& relativePath) const;

private:
    std::filesystem::path basePath_;
};

} // namespace sokomoja
