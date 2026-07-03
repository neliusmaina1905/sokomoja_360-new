#include "sokomoja/migration_workflow.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>

namespace sokomoja {

JsonValue LegacyFieldFinding::toJson() const {
    JsonValue::object_type obj;
    obj["userId"] = JsonValue(userId);
    obj["field"] = JsonValue(field);
    obj["value"] = JsonValue(value);
    obj["normalized"] = JsonValue(normalized);
    obj["decision"] = JsonValue(decision);
    return JsonValue(obj);
}

JsonValue MigrationBatchSummary::toJson() const {
    JsonValue::array_type migratedJson;
    for (const auto& record : migrated) migratedJson.emplace_back(record.toJson());
    JsonValue::array_type findingJson;
    for (const auto& finding : findings) findingJson.emplace_back(finding.toJson());
    JsonValue::object_type counts;
    for (const auto& [platform, count] : platformCounts) counts[platform] = JsonValue(static_cast<double>(count));
    JsonValue::object_type obj;
    obj["migrated"] = JsonValue(migratedJson);
    obj["findings"] = JsonValue(findingJson);
    obj["platformCounts"] = JsonValue(counts);
    obj["validation"] = JsonValue(validation.summary());
    return JsonValue(obj);
}

std::string MigrationWorkflow::normalizeSocialUrl(const std::string& platform, const std::string& value) const {
    std::string v = util::trim(value);
    if (v.empty()) return {};
    std::string lower = util::toLower(v);
    if (util::startsWith(lower, "http://") || util::startsWith(lower, "https://")) return v;
    std::string cleaned = v;
    if (!cleaned.empty() && cleaned.front() == '@') cleaned.erase(cleaned.begin());
    if (platform == "whatsapp") {
        std::string digits;
        for (char c : cleaned) if (std::isdigit(static_cast<unsigned char>(c))) digits.push_back(c);
        return digits.empty() ? cleaned : "https://wa.me/" + digits;
    }
    if (platform == "facebook") return "https://facebook.com/" + cleaned;
    if (platform == "instagram") return "https://instagram.com/" + cleaned;
    if (platform == "x" || platform == "twitter") return "https://x.com/" + cleaned;
    if (platform == "tiktok") return "https://tiktok.com/@" + cleaned;
    return cleaned;
}

LegacyFieldFinding MigrationWorkflow::inspectField(const User& user, const std::string& field, const JsonValue& value) const {
    LegacyFieldFinding finding;
    finding.userId = user.id;
    finding.field = field;
    finding.value = value.asString();
    std::string key = util::toLower(field);
    std::string platform = key;
    if (key == "fb" || key == "facebooklink") platform = "facebook";
    if (key == "ig" || key == "insta") platform = "instagram";
    if (key == "twitter") platform = "x";
    finding.normalized = normalizeSocialUrl(platform, finding.value);
    if (finding.value.empty()) finding.decision = "empty retained as missing";
    else if (finding.normalized == finding.value) finding.decision = "already normalized or custom legacy value";
    else finding.decision = "normalized to canonical URL";
    return finding;
}

MigrationBatchSummary MigrationWorkflow::migrate(std::string_view input) const {
    try {
        return migrate(parseJson(input));
    } catch (const std::exception& e) {
        MigrationBatchSummary summary;
        summary.validation.error("migration.workflow.parse", "body", e.what());
        return summary;
    }
}

MigrationBatchSummary MigrationWorkflow::migrate(const JsonValue& root) const {
    MigrationBatchSummary summary;
    try {
        JsonValue::array_type items;
        if (root.isArray()) items = root.asArray();
        else if (root.isObject() && root["users"].isArray()) items = root["users"].asArray();
        else if (root.isObject()) items.push_back(root);
        else summary.validation.error("migration.workflow.shape", "body", "expected user object or array");
        for (const auto& item : items) {
            MigrationRecord record = migrateUserSocialRecord(item);
            std::vector<std::string> candidateFields = {"facebook", "fb", "facebookLink", "instagram", "ig", "insta", "twitter", "x", "whatsapp", "tiktok", "website"};
            for (const auto& field : candidateFields) {
                if (!item.isObject() || !item.contains(field)) continue;
                auto finding = inspectField(record.user, field, item[field]);
                summary.findings.push_back(finding);
                if (!finding.normalized.empty()) summary.platformCounts[util::toLower(field)]++;
            }
            for (const auto& [platform, value] : record.normalizedSocials) {
                (void)value;
                summary.platformCounts[platform]++;
            }
            if (record.user.id.empty()) summary.validation.warning("migration.user.id", "id", "legacy user without id migrated with empty id");
            for (const auto& warning : record.warnings) summary.validation.warning("migration.record", record.user.id, warning);
            summary.migrated.push_back(record);
        }
    } catch (const std::exception& e) {
        summary.validation.error("migration.workflow.failure", "body", e.what());
    }
    return summary;
}

} // namespace sokomoja
