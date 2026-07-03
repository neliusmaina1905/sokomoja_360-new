#include "sokomoja/migration.hpp"
#include "sokomoja/util.hpp"
#include <set>

namespace sokomoja {

JsonValue MigrationRecord::toJson() const {
    JsonValue::object_type obj;
    obj["user"] = user.toJson();
    JsonValue::object_type socials; for (const auto& [k,v] : normalizedSocials) socials[k] = JsonValue(v);
    JsonValue::array_type warn; for (const auto& w : warnings) warn.emplace_back(w);
    obj["socialLinks"] = JsonValue(socials); obj["warnings"] = JsonValue(warn); obj["original"] = original;
    return JsonValue(obj);
}

MigrationRecord migrateUserSocialRecord(const JsonValue& value) {
    MigrationRecord record;
    record.original = value;
    record.user = userFromJson(value);
    static const std::set<std::string> socialKeys{"facebook", "instagram", "twitter", "x", "tiktok", "whatsapp", "website"};
    auto add = [&](std::string key, std::string val) {
        key = util::toLower(util::trim(key));
        val = util::trim(val);
        if (val.empty()) return;
        if (key == "twitter") key = "x";
        if (key == "phone") key = "whatsapp";
        if (!socialKeys.count(key)) record.warnings.push_back("unknown social field: " + key);
        record.normalizedSocials[key] = val;
    };
    if (value["socialLinks"].isObject()) for (const auto& [k,v] : value["socialLinks"].asObject()) add(k, v.asString());
    if (value["socials"].isObject()) for (const auto& [k,v] : value["socials"].asObject()) add(k, v.asString());
    for (const auto& key : {"facebook", "instagram", "twitter", "x", "tiktok", "whatsapp", "website", "phone"}) if (value[key].isString()) add(key, value[key].asString());
    if (value["socialLinks"].isString()) {
        for (const auto& item : util::split(value["socialLinks"].asString(), ',', false)) {
            auto parts = util::split(item, ':', true);
            if (parts.size() >= 2) add(parts[0], parts[1]);
            else record.warnings.push_back("unparsed social link token: " + item);
        }
    }
    return record;
}

std::vector<MigrationRecord> migrateUsersSocialRecords(std::string_view input) {
    JsonValue root = parseJson(input);
    std::vector<MigrationRecord> out;
    if (root.isArray()) for (const auto& item : root.asArray()) out.push_back(migrateUserSocialRecord(item));
    else if (root["users"].isArray()) for (const auto& item : root["users"].asArray()) out.push_back(migrateUserSocialRecord(item));
    else if (root.isObject()) out.push_back(migrateUserSocialRecord(root));
    else throw ParseError("migration JSON must be object or array");
    return out;
}

} // namespace sokomoja
