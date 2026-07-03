#include "sokomoja/errors.hpp"
#include <sstream>

namespace sokomoja {

void ValidationResult::add(IssueSeverity severity, std::string code, std::string field, std::string message) {
    issues.push_back({severity, std::move(code), std::move(field), std::move(message)});
}

void ValidationResult::error(std::string code, std::string field, std::string message) {
    add(IssueSeverity::Error, std::move(code), std::move(field), std::move(message));
}

void ValidationResult::warning(std::string code, std::string field, std::string message) {
    add(IssueSeverity::Warning, std::move(code), std::move(field), std::move(message));
}

void ValidationResult::info(std::string code, std::string field, std::string message) {
    add(IssueSeverity::Info, std::move(code), std::move(field), std::move(message));
}

bool ValidationResult::ok() const {
    for (const auto& issue : issues) {
        if (issue.severity == IssueSeverity::Error) return false;
    }
    return true;
}

bool ValidationResult::hasWarnings() const {
    for (const auto& issue : issues) {
        if (issue.severity == IssueSeverity::Warning) return true;
    }
    return false;
}

std::size_t ValidationResult::errorCount() const {
    std::size_t count = 0;
    for (const auto& issue : issues) {
        if (issue.severity == IssueSeverity::Error) ++count;
    }
    return count;
}

void ValidationResult::merge(const ValidationResult& other) {
    issues.insert(issues.end(), other.issues.begin(), other.issues.end());
}

std::string ValidationResult::summary() const {
    std::ostringstream out;
    out << (ok() ? "ok" : "invalid") << " errors=" << errorCount() << " issues=" << issues.size();
    for (const auto& issue : issues) {
        out << "\n";
        if (issue.severity == IssueSeverity::Error) out << "error";
        else if (issue.severity == IssueSeverity::Warning) out << "warning";
        else out << "info";
        out << ":" << issue.code;
        if (!issue.field.empty()) out << " field=" << issue.field;
        out << " " << issue.message;
    }
    return out.str();
}

} // namespace sokomoja
