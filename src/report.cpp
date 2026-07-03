#include "sokomoja/report.hpp"
#include "sokomoja/util.hpp"
#include <set>

namespace sokomoja {

std::string reportStatusName(ReportStatus status) {
    switch (status) {
        case ReportStatus::Open: return "open";
        case ReportStatus::Reviewing: return "reviewing";
        case ReportStatus::Resolved: return "resolved";
        case ReportStatus::Dismissed: return "dismissed";
    }
    return "open";
}

ReportStatus parseReportStatus(const std::string& value) {
    std::string s = util::toLower(util::trim(value));
    if (s == "reviewing" || s == "in_review") return ReportStatus::Reviewing;
    if (s == "resolved" || s == "closed") return ReportStatus::Resolved;
    if (s == "dismissed" || s == "rejected") return ReportStatus::Dismissed;
    return ReportStatus::Open;
}

ValidationResult Report::validate() const {
    ValidationResult r;
    static const std::set<std::string> reasons{"spam", "fraud", "wrong_category", "offensive", "duplicate", "sold", "other"};
    if (listingId.empty()) r.error("report.listing.empty", "listingId", "listing id is required");
    if (reporterId.empty()) r.warning("report.reporter.empty", "reporterId", "anonymous legacy report");
    if (!reason.empty() && !reasons.count(util::toLower(reason))) r.warning("report.reason.unknown", "reason", "unknown report reason retained for admin review");
    if (severity < 1 || severity > 5) r.warning("report.severity.range", "severity", "severity outside nominal 1-5 range");
    return r;
}

JsonValue Report::toJson() const {
    JsonValue::object_type obj;
    obj["id"] = JsonValue(id); obj["listingId"] = JsonValue(listingId); obj["sellerId"] = JsonValue(sellerId);
    obj["reporterId"] = JsonValue(reporterId); obj["reason"] = JsonValue(reason); obj["details"] = JsonValue(details);
    obj["severity"] = JsonValue(static_cast<double>(severity)); obj["status"] = JsonValue(reportStatusName(status));
    return JsonValue(obj);
}

Report reportFromJson(const JsonValue& value) {
    if (!value.isObject()) throw ParseError("report must be object");
    Report r;
    r.id = value["id"].asString(value["_id"].asString());
    r.listingId = value["listingId"].asString(value["listing"].asString());
    r.sellerId = value["sellerId"].asString(value["seller"].asString());
    r.reporterId = value["reporterId"].asString(value["userId"].asString(value["buyerId"].asString()));
    r.reason = util::toLower(value["reason"].asString(value["category"].asString("other")));
    r.details = util::compactWhitespace(value["details"].asString(value["message"].asString()));
    r.severity = static_cast<int>(value["severity"].asNumber(value["priority"].asNumber(1)));
    r.status = parseReportStatus(value["status"].asString());
    return r;
}

std::vector<Report> reportsFromJsonText(std::string_view input) {
    JsonValue root = parseJson(input);
    std::vector<Report> out;
    if (root.isArray()) for (const auto& item : root.asArray()) out.push_back(reportFromJson(item));
    else if (root["reports"].isArray()) for (const auto& item : root["reports"].asArray()) out.push_back(reportFromJson(item));
    else if (root.isObject()) out.push_back(reportFromJson(root));
    else throw ParseError("report JSON must be object or array");
    return out;
}

} // namespace sokomoja
