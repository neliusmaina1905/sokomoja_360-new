#include "sokomoja/analytics.hpp"

namespace sokomoja {

JsonValue AnalyticsSummary::toJson() const {
    JsonValue::object_type obj;
    obj["totalReports"] = JsonValue(static_cast<double>(totalReports));
    obj["unresolvedReports"] = JsonValue(static_cast<double>(unresolvedReports));
    obj["activeListings"] = JsonValue(static_cast<double>(activeListings));
    obj["averageRating"] = JsonValue(averageRating);
    JsonValue::object_type byReason; for (const auto& [k,v] : reportsByReason) byReason[k] = JsonValue(static_cast<double>(v));
    JsonValue::object_type bySeller; for (const auto& [k,v] : reportsBySeller) bySeller[k] = JsonValue(static_cast<double>(v));
    JsonValue::object_type byCounty; for (const auto& [k,v] : listingsByCounty) byCounty[k] = JsonValue(static_cast<double>(v));
    obj["reportsByReason"] = JsonValue(byReason); obj["reportsBySeller"] = JsonValue(bySeller); obj["listingsByCounty"] = JsonValue(byCounty);
    return JsonValue(obj);
}

AnalyticsSummary aggregateReports(const std::vector<Report>& reports) {
    AnalyticsSummary s;
    s.totalReports = reports.size();
    for (const auto& r : reports) {
        if (r.status == ReportStatus::Open || r.status == ReportStatus::Reviewing) ++s.unresolvedReports;
        ++s.reportsByReason[r.reason.empty() ? "other" : r.reason];
        if (!r.sellerId.empty()) ++s.reportsBySeller[r.sellerId];
    }
    return s;
}

AnalyticsSummary aggregateMarketplace(const std::vector<Listing>& listings, const std::vector<Report>& reports, const std::vector<Review>& reviews) {
    AnalyticsSummary s = aggregateReports(reports);
    for (const auto& l : listings) {
        if (l.isVisible()) ++s.activeListings;
        if (!l.county.empty()) ++s.listingsByCounty[l.county];
    }
    double total = 0.0; int count = 0;
    for (const auto& review : reviews) if (review.rating > 0) { total += review.rating; ++count; }
    s.averageRating = count ? total / count : 0.0;
    return s;
}

} // namespace sokomoja
