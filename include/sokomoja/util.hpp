#pragma once
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sokomoja::util {

std::string trim(std::string_view input);
std::string toLower(std::string_view input);
std::vector<std::string> split(std::string_view input, char delimiter, bool keepEmpty = true);
bool startsWith(std::string_view value, std::string_view prefix);
bool endsWith(std::string_view value, std::string_view suffix);
std::string extensionOf(std::string_view filename);
std::string basename(std::string_view path);
std::string normalizePath(std::string_view path);
std::string urlDecode(std::string_view value);
std::map<std::string, std::vector<std::string>> parseQueryMulti(std::string_view query);
std::map<std::string, std::string> parseQueryLastValue(std::string_view query);
std::optional<double> parseDouble(std::string_view value);
std::optional<std::int64_t> parseInt64(std::string_view value);
std::string join(const std::vector<std::string>& items, std::string_view delimiter);
std::string compactWhitespace(std::string_view value);
std::string safeId(std::string_view value);

} // namespace sokomoja::util
