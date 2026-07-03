#include "sokomoja/json_store.hpp"
#include "sokomoja/util.hpp"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace sokomoja {
namespace {
const JsonValue kNull;

class Parser {
public:
    explicit Parser(std::string_view input) : input_(input) {}

    JsonValue parse() {
        skipWs();
        JsonValue v = parseValue();
        skipWs();
        if (pos_ != input_.size()) throw ParseError("unexpected trailing JSON input at byte " + std::to_string(pos_));
        return v;
    }

private:
    std::string_view input_;
    std::size_t pos_{0};

    void skipWs() {
        while (pos_ < input_.size() && std::isspace(static_cast<unsigned char>(input_[pos_]))) ++pos_;
    }

    char peek() const { return pos_ < input_.size() ? input_[pos_] : '\0'; }
    char get() { if (pos_ >= input_.size()) throw ParseError("unexpected end of JSON"); return input_[pos_++]; }

    bool consume(std::string_view s) {
        if (input_.substr(pos_, s.size()) == s) { pos_ += s.size(); return true; }
        return false;
    }

    JsonValue parseValue() {
        skipWs();
        char c = peek();
        if (c == '"') return JsonValue(parseString());
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parseNumber();
        if (consume("true")) return JsonValue(true);
        if (consume("false")) return JsonValue(false);
        if (consume("null")) return JsonValue(nullptr);
        throw ParseError("invalid JSON value at byte " + std::to_string(pos_));
    }

    std::string parseString() {
        if (get() != '"') throw ParseError("expected string");
        std::string out;
        while (pos_ < input_.size()) {
            char c = get();
            if (c == '"') return out;
            if (c == '\\') {
                char e = get();
                switch (e) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        // Preserve non-ASCII escapes as a readable placeholder rather than rejecting legacy data.
                        if (pos_ + 4 > input_.size()) throw ParseError("truncated unicode escape");
                        std::string hex(input_.substr(pos_, 4));
                        pos_ += 4;
                        out += "\\u" + hex;
                        break;
                    }
                    default: out.push_back(e); break;
                }
            } else {
                out.push_back(c);
            }
        }
        throw ParseError("unterminated string");
    }

    JsonValue parseNumber() {
        std::size_t start = pos_;
        if (peek() == '-') ++pos_;
        while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) ++pos_;
        if (peek() == '.') { ++pos_; while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) ++pos_; }
        if (peek() == 'e' || peek() == 'E') {
            ++pos_;
            if (peek() == '+' || peek() == '-') ++pos_;
            while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) ++pos_;
        }
        std::string number(input_.substr(start, pos_ - start));
        char* end = nullptr;
        double value = std::strtod(number.c_str(), &end);
        if (end == number.c_str() || !std::isfinite(value)) throw ParseError("invalid JSON number: " + number);
        return JsonValue(value);
    }

    JsonValue parseArray() {
        get();
        JsonValue::array_type arr;
        skipWs();
        if (peek() == ']') { get(); return JsonValue(arr); }
        while (true) {
            arr.push_back(parseValue());
            skipWs();
            char c = get();
            if (c == ']') break;
            if (c != ',') throw ParseError("expected comma in array");
        }
        return JsonValue(arr);
    }

    JsonValue parseObject() {
        get();
        JsonValue::object_type obj;
        skipWs();
        if (peek() == '}') { get(); return JsonValue(obj); }
        while (true) {
            skipWs();
            if (peek() != '"') throw ParseError("expected object key string");
            std::string key = parseString();
            skipWs();
            if (get() != ':') throw ParseError("expected colon after object key");
            obj[key] = parseValue();
            skipWs();
            char c = get();
            if (c == '}') break;
            if (c != ',') throw ParseError("expected comma in object");
        }
        return JsonValue(obj);
    }
};

std::string escapeJson(std::string_view s) {
    std::ostringstream out;
    out << '"';
    for (char c : s) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(static_cast<unsigned char>(c));
                else out << c;
        }
    }
    out << '"';
    return out.str();
}

void dumpImpl(const JsonValue& value, std::ostringstream& out, int indent, int depth) {
    auto pad = [&](int d){ if (indent >= 0) out << std::string(static_cast<std::size_t>(d * indent), ' '); };
    switch (value.type()) {
        case JsonValue::Type::Null: out << "null"; break;
        case JsonValue::Type::Bool: out << (value.asBool() ? "true" : "false"); break;
        case JsonValue::Type::Number: out << std::setprecision(15) << value.asNumber(); break;
        case JsonValue::Type::String: out << escapeJson(value.asString()); break;
        case JsonValue::Type::Array: {
            out << '[';
            bool first = true;
            for (const auto& item : value.asArray()) {
                if (!first) out << ',';
                if (indent >= 0) { out << '\n'; pad(depth + 1); }
                dumpImpl(item, out, indent, depth + 1);
                first = false;
            }
            if (!value.asArray().empty() && indent >= 0) { out << '\n'; pad(depth); }
            out << ']';
            break;
        }
        case JsonValue::Type::Object: {
            out << '{';
            bool first = true;
            for (const auto& [key, item] : value.asObject()) {
                if (!first) out << ',';
                if (indent >= 0) { out << '\n'; pad(depth + 1); }
                out << escapeJson(key) << (indent >= 0 ? ": " : ":");
                dumpImpl(item, out, indent, depth + 1);
                first = false;
            }
            if (!value.asObject().empty() && indent >= 0) { out << '\n'; pad(depth); }
            out << '}';
            break;
        }
    }
}
} // namespace

JsonValue::JsonValue() = default;
JsonValue::JsonValue(std::nullptr_t) {}
JsonValue::JsonValue(bool value) : type_(Type::Bool), bool_(value) {}
JsonValue::JsonValue(double value) : type_(Type::Number), number_(value) {}
JsonValue::JsonValue(std::string value) : type_(Type::String), string_(std::move(value)) {}
JsonValue::JsonValue(const char* value) : type_(Type::String), string_(value ? value : "") {}
JsonValue::JsonValue(array_type value) : type_(Type::Array), array_(std::move(value)) {}
JsonValue::JsonValue(object_type value) : type_(Type::Object), object_(std::move(value)) {}

JsonValue::Type JsonValue::type() const { return type_; }
bool JsonValue::isNull() const { return type_ == Type::Null; }
bool JsonValue::isBool() const { return type_ == Type::Bool; }
bool JsonValue::isNumber() const { return type_ == Type::Number; }
bool JsonValue::isString() const { return type_ == Type::String; }
bool JsonValue::isArray() const { return type_ == Type::Array; }
bool JsonValue::isObject() const { return type_ == Type::Object; }
bool JsonValue::asBool(bool fallback) const { return isBool() ? bool_ : fallback; }
double JsonValue::asNumber(double fallback) const { return isNumber() ? number_ : fallback; }
std::string JsonValue::asString(std::string fallback) const {
    if (isString()) return string_;
    if (isNumber()) { std::ostringstream s; s << std::setprecision(15) << number_; return s.str(); }
    if (isBool()) return bool_ ? "true" : "false";
    return fallback;
}
const JsonValue::array_type& JsonValue::asArray() const { if (!isArray()) return kNull.array_; return array_; }
const JsonValue::object_type& JsonValue::asObject() const { if (!isObject()) return kNull.object_; return object_; }
JsonValue::array_type& JsonValue::asArray() { if (!isArray()) { type_ = Type::Array; array_.clear(); } return array_; }
JsonValue::object_type& JsonValue::asObject() { if (!isObject()) { type_ = Type::Object; object_.clear(); } return object_; }

bool JsonValue::contains(const std::string& key) const { return isObject() && object_.find(key) != object_.end(); }
const JsonValue& JsonValue::at(const std::string& key) const { auto it = object_.find(key); return it == object_.end() ? kNull : it->second; }
const JsonValue& JsonValue::operator[](const std::string& key) const { return at(key); }
JsonValue& JsonValue::operator[](const std::string& key) { if (!isObject()) { type_ = Type::Object; object_.clear(); } return object_[key]; }

JsonValue parseJson(std::string_view input) { return Parser(input).parse(); }
std::optional<JsonValue> tryParseJson(std::string_view input, std::string* error) {
    try { return parseJson(input); }
    catch (const std::exception& e) { if (error) *error = e.what(); return std::nullopt; }
}

std::string dumpJson(const JsonValue& value, int indent) {
    std::ostringstream out;
    dumpImpl(value, out, indent, 0);
    return out.str();
}

JsonStore::JsonStore(std::filesystem::path basePath) : basePath_(std::move(basePath)) {}
std::filesystem::path JsonStore::resolve(const std::filesystem::path& relativePath) const { return basePath_ / relativePath; }

JsonValue JsonStore::read(const std::filesystem::path& relativePath) const {
    std::ifstream in(resolve(relativePath));
    if (!in) throw NotFoundError("unable to open JSON file: " + resolve(relativePath).string());
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return parseJson(buffer.str());
}

void JsonStore::write(const std::filesystem::path& relativePath, const JsonValue& value) const {
    auto path = resolve(relativePath);
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path);
    if (!out) throw SokoError("unable to write JSON file: " + path.string());
    out << dumpJson(value, 2) << '\n';
}

std::vector<JsonValue> JsonStore::readArray(const std::filesystem::path& relativePath) const {
    JsonValue value = read(relativePath);
    if (value.isArray()) return value.asArray();
    if (value.isObject()) return {value};
    throw ParseError("JSON store value is not an array or object: " + relativePath.string());
}

} // namespace sokomoja
