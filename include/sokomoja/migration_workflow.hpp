#pragma once
#include "sokomoja/migration.hpp"
#include <map>
#include <string>
#include <vector>

namespace sokomoja {

struct LegacyFieldFinding {
    std::string userId;
    std::string field;
    std::string value;
    std::string normalized;
    std::string decision;
    JsonValue toJson() const;
};

struct MigrationBatchSummary {
    std::vector<MigrationRecord> migrated;
    std::vector<LegacyFieldFinding> findings;
    std::map<std::string, std::size_t> platformCounts;
    ValidationResult validation;
    JsonValue toJson() const;
};

class MigrationWorkflow {
public:
    MigrationBatchSummary migrate(std::string_view input) const;
    MigrationBatchSummary migrate(const JsonValue& root) const;
    LegacyFieldFinding inspectField(const User& user, const std::string& field, const JsonValue& value) const;
    std::string normalizeSocialUrl(const std::string& platform, const std::string& value) const;
};

} // namespace sokomoja
