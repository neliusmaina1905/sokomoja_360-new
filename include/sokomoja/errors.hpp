#pragma once
#include <stdexcept>
#include <string>
#include <vector>

namespace sokomoja {

enum class IssueSeverity { Info, Warning, Error };

struct ValidationIssue {
    IssueSeverity severity{IssueSeverity::Error};
    std::string code;
    std::string field;
    std::string message;
};

struct ValidationResult {
    std::vector<ValidationIssue> issues;

    void add(IssueSeverity severity, std::string code, std::string field, std::string message);
    void error(std::string code, std::string field, std::string message);
    void warning(std::string code, std::string field, std::string message);
    void info(std::string code, std::string field, std::string message);
    bool ok() const;
    bool hasWarnings() const;
    std::size_t errorCount() const;
    std::string summary() const;
    void merge(const ValidationResult& other);
};

class SokoError : public std::runtime_error {
public:
    explicit SokoError(const std::string& message) : std::runtime_error(message) {}
};

class ParseError : public SokoError {
public:
    explicit ParseError(const std::string& message) : SokoError(message) {}
};

class NotFoundError : public SokoError {
public:
    explicit NotFoundError(const std::string& message) : SokoError(message) {}
};

} // namespace sokomoja
