#pragma once
#include "sokomoja/json_store.hpp"
#include "sokomoja/user.hpp"
#include <map>
#include <string>
#include <vector>

namespace sokomoja {

struct MigrationRecord {
    User user;
    std::map<std::string, std::string> normalizedSocials;
    std::vector<std::string> warnings;
    JsonValue original;

    JsonValue toJson() const;
};

MigrationRecord migrateUserSocialRecord(const JsonValue& value);
std::vector<MigrationRecord> migrateUsersSocialRecords(std::string_view input);

} // namespace sokomoja
