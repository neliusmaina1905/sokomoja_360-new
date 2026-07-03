#pragma once
#include "sokomoja/listing.hpp"
#include "sokomoja/report.hpp"
#include "sokomoja/review.hpp"
#include <map>
#include <string>
#include <vector>

namespace sokomoja {

struct AnalyticsSummary {
    std::size_t totalReports{0};
    std::size_t unresolvedReports{0};
    std::size_t activeListings{0};
    double averageRating{0.0};
    std::map<std::string, int> reportsByReason;
    std::map<std::string, int> reportsBySeller;
    std::map<std::string, int> listingsByCounty;

    JsonValue toJson() const;
};

AnalyticsSummary aggregateReports(const std::vector<Report>& reports);
AnalyticsSummary aggregateMarketplace(const std::vector<Listing>& listings, const std::vector<Report>& reports, const std::vector<Review>& reviews = {});

} // namespace sokomoja
