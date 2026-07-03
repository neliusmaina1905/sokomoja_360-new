#include "sokomoja/data_quality.hpp"
#include "sokomoja/util.hpp"
#include <set>

namespace sokomoja {

JsonValue DataQualityFinding::toJson() const {
    JsonValue::object_type obj;
    obj["code"] = JsonValue(code);
    obj["entity"] = JsonValue(entity);
    obj["id"] = JsonValue(id);
    obj["severity"] = JsonValue(severity);
    obj["message"] = JsonValue(message);
    return JsonValue(obj);
}

JsonValue DataQualityReport::toJson() const {
    JsonValue::array_type findingJson;
    for (const auto& finding : findings) findingJson.emplace_back(finding.toJson());
    JsonValue::object_type obj;
    obj["findings"] = JsonValue(findingJson);
    obj["listingCount"] = JsonValue(static_cast<double>(listingCount));
    obj["userCount"] = JsonValue(static_cast<double>(userCount));
    obj["reportCount"] = JsonValue(static_cast<double>(reportCount));
    obj["reviewCount"] = JsonValue(static_cast<double>(reviewCount));
    obj["threadCount"] = JsonValue(static_cast<double>(threadCount));
    return JsonValue(obj);
}

static void addFinding(DataQualityReport& report, std::string code, std::string entity, std::string id, std::string severity, std::string message) {
    report.findings.push_back({std::move(code), std::move(entity), std::move(id), std::move(severity), std::move(message)});
}

DataQualityReport DataQualityAuditor::audit(const MarketplaceRepository& repo) const {
    DataQualityReport report;
    report.listingCount = repo.listings.size();
    report.userCount = repo.users.size() + repo.sellers.size() + repo.buyers.size();
    report.reportCount = repo.reports.size();
    report.reviewCount = repo.reviews.size();
    report.threadCount = repo.threads.size();
    auditListings(repo, report);
    auditReports(repo, report);
    auditReviews(repo, report);
    auditThreads(repo, report);
    return report;
}

void DataQualityAuditor::auditListings(const MarketplaceRepository& repo, DataQualityReport& report) const {
    std::set<std::string> ids;
    for (const auto& listing : repo.listings) {
        if (!ids.insert(listing.id).second) addFinding(report, "listing.duplicate_id", "listing", listing.id, "error", "duplicate listing id");
        auto validation = listing.validate();
        for (const auto& issue : validation.issues) addFinding(report, issue.code, "listing", listing.id, issue.severity == IssueSeverity::Error ? "error" : "warning", issue.message);
        if (listing.status == ListingStatus::Active && listing.archived) addFinding(report, "listing.active_archived", "listing", listing.id, "warning", "active listing is also archived");
        if (listing.price > 10000000) addFinding(report, "listing.price.outlier", "listing", listing.id, "info", "listing price is unusually high for normal marketplace flow");
        if (listing.views < 0) addFinding(report, "listing.views.negative", "listing", listing.id, "error", "view counter is negative");
    }
}

void DataQualityAuditor::auditReports(const MarketplaceRepository& repo, DataQualityReport& report) const {
    std::set<std::string> listingIds;
    for (const auto& listing : repo.listings) listingIds.insert(listing.id);
    for (const auto& r : repo.reports) {
        auto validation = r.validate();
        for (const auto& issue : validation.issues) addFinding(report, issue.code, "report", r.id, issue.severity == IssueSeverity::Error ? "error" : "warning", issue.message);
        if (!r.listingId.empty() && !listingIds.count(r.listingId)) addFinding(report, "report.listing_missing", "report", r.id, "warning", "report references listing absent from repository snapshot");
        if (r.status == ReportStatus::Resolved && r.details.empty()) addFinding(report, "report.resolved.no_details", "report", r.id, "info", "resolved report has no details");
    }
}

void DataQualityAuditor::auditReviews(const MarketplaceRepository& repo, DataQualityReport& report) const {
    std::set<std::string> listingIds;
    for (const auto& listing : repo.listings) listingIds.insert(listing.id);
    for (const auto& review : repo.reviews) {
        auto validation = review.validate();
        for (const auto& issue : validation.issues) addFinding(report, issue.code, "review", review.id, issue.severity == IssueSeverity::Error ? "error" : "warning", issue.message);
        if (!review.listingId.empty() && !listingIds.count(review.listingId)) addFinding(report, "review.listing_missing", "review", review.id, "warning", "review references listing absent from repository snapshot");
        if (review.hidden && review.rating >= 4) addFinding(report, "review.hidden_positive", "review", review.id, "info", "positive review is hidden and may require moderation audit");
    }
}

void DataQualityAuditor::auditThreads(const MarketplaceRepository& repo, DataQualityReport& report) const {
    for (const auto& thread : repo.threads) {
        auto validation = thread.validate();
        for (const auto& issue : validation.issues) addFinding(report, issue.code, "thread", thread.id, issue.severity == IssueSeverity::Error ? "error" : "warning", issue.message);
        if (thread.messages.size() > 100) addFinding(report, "thread.long", "thread", thread.id, "info", "long thread may need pagination in API route");
        for (const auto& message : thread.messages) {
            if (!thread.listingId.empty() && !message.listingId.empty() && message.listingId != thread.listingId) addFinding(report, "message.listing_mismatch", "message", message.id, "warning", "message listing id differs from thread listing id");
        }
    }
}

void DataQualityAuditor::auditJsonShape(const JsonValue& root, DataQualityReport& report) const {
    if (!root.isObject()) {
        addFinding(report, "json.root.shape", "json", "root", "error", "root must be object for repository import");
        return;
    }
    for (const std::string key : {"users", "sellers", "buyers", "listings", "reports", "reviews", "threads"}) {
        if (root.contains(key) && !root[key].isArray()) addFinding(report, "json.array.expected", "json", key, "warning", "repository field is present but is not an array");
    }
}

} // namespace sokomoja
