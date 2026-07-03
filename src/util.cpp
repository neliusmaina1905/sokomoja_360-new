#include "sokomoja/util.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <iomanip>
#include <sstream>

namespace sokomoja::util {

std::string trim(std::string_view input) {
    std::size_t begin = 0;
    while (begin < input.size() && std::isspace(static_cast<unsigned char>(input[begin]))) ++begin;
    std::size_t end = input.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(input[end - 1]))) --end;
    return std::string(input.substr(begin, end - begin));
}

std::string toLower(std::string_view input) {
    std::string out(input);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
    return out;
}

std::vector<std::string> split(std::string_view input, char delimiter, bool keepEmpty) {
    std::vector<std::string> result;
    std::size_t start = 0;
    while (start <= input.size()) {
        std::size_t pos = input.find(delimiter, start);
        if (pos == std::string_view::npos) pos = input.size();
        if (keepEmpty || pos > start) result.emplace_back(input.substr(start, pos - start));
        if (pos == input.size()) break;
        start = pos + 1;
    }
    return result;
}

bool startsWith(std::string_view value, std::string_view prefix) {
    return value.size() >= prefix.size() && value.substr(0, prefix.size()) == prefix;
}

bool endsWith(std::string_view value, std::string_view suffix) {
    return value.size() >= suffix.size() && value.substr(value.size() - suffix.size()) == suffix;
}

std::string basename(std::string_view path) {
    std::size_t pos = path.find_last_of("/\\");
    if (pos == std::string_view::npos) return std::string(path);
    return std::string(path.substr(pos + 1));
}

std::string extensionOf(std::string_view filename) {
    std::string base = basename(filename);
    std::size_t pos = base.find_last_of('.');
    if (pos == std::string::npos || pos + 1 >= base.size()) return "";
    return toLower(std::string_view(base).substr(pos + 1));
}

std::string normalizePath(std::string_view path) {
    std::vector<std::string> stack;
    std::string temp(path);
    std::replace(temp.begin(), temp.end(), '\\', '/');
    for (const auto& part : split(temp, '/', false)) {
        if (part == ".") continue;
        if (part == "..") {
            if (!stack.empty()) stack.pop_back();
            else stack.push_back("..");
        } else {
            stack.push_back(part);
        }
    }
    std::string out = join(stack, "/");
    if (startsWith(path, "/")) out = "/" + out;
    return out;
}

std::string urlDecode(std::string_view value) {
    std::string out;
    out.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        char c = value[i];
        if (c == '+') {
            out.push_back(' ');
        } else if (c == '%' && i + 2 < value.size()) {
            auto hex = [](char h) -> int {
                if (h >= '0' && h <= '9') return h - '0';
                if (h >= 'a' && h <= 'f') return 10 + h - 'a';
                if (h >= 'A' && h <= 'F') return 10 + h - 'A';
                return -1;
            };
            int hi = hex(value[i + 1]);
            int lo = hex(value[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out.push_back(static_cast<char>((hi << 4) | lo));
                i += 2;
            } else {
                out.push_back(c);
            }
        } else {
            out.push_back(c);
        }
    }
    return out;
}

std::map<std::string, std::vector<std::string>> parseQueryMulti(std::string_view query) {
    std::map<std::string, std::vector<std::string>> out;
    std::string q(query);
    if (!q.empty() && q[0] == '?') q.erase(q.begin());
    for (const auto& pair : split(q, '&', false)) {
        std::size_t eq = pair.find('=');
        std::string key = urlDecode(eq == std::string::npos ? pair : pair.substr(0, eq));
        std::string value = eq == std::string::npos ? "" : urlDecode(std::string_view(pair).substr(eq + 1));
        key = trim(key);
        if (!key.empty()) out[key].push_back(trim(value));
    }
    return out;
}

std::map<std::string, std::string> parseQueryLastValue(std::string_view query) {
    std::map<std::string, std::string> out;
    for (auto& item : parseQueryMulti(query)) {
        if (!item.second.empty()) out[item.first] = item.second.back();
    }
    return out;
}

std::optional<double> parseDouble(std::string_view value) {
    std::string s = trim(value);
    if (s.empty()) return std::nullopt;
    char* end = nullptr;
    double v = std::strtod(s.c_str(), &end);
    if (end == s.c_str()) return std::nullopt;
    while (*end) {
        if (!std::isspace(static_cast<unsigned char>(*end))) return std::nullopt;
        ++end;
    }
    return v;
}

std::optional<std::int64_t> parseInt64(std::string_view value) {
    std::string s = trim(value);
    if (s.empty()) return std::nullopt;
    std::int64_t result = 0;
    auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), result);
    if (ec != std::errc() || ptr != s.data() + s.size()) return std::nullopt;
    return result;
}

std::string join(const std::vector<std::string>& items, std::string_view delimiter) {
    std::ostringstream out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i) out << delimiter;
        out << items[i];
    }
    return out.str();
}

std::string compactWhitespace(std::string_view value) {
    std::string out;
    bool inSpace = false;
    for (char c : value) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (!inSpace) out.push_back(' ');
            inSpace = true;
        } else {
            out.push_back(c);
            inSpace = false;
        }
    }
    return trim(out);
}

std::string safeId(std::string_view value) {
    std::string out;
    for (char c : value) {
        unsigned char u = static_cast<unsigned char>(c);
        if (std::isalnum(u) || c == '-' || c == '_' || c == '.') out.push_back(c);
        else if (std::isspace(u) || c == '/') out.push_back('-');
    }
    return trim(out);
}

} // namespace sokomoja::util
