#pragma once
#include "sokomoja/marketplace_repository.hpp"
#include <string>
#include <vector>

namespace sokomoja {

struct DataQualityFinding {
    std::string code;
    std::string entity;
    std::string id;
    std::string severity;
    std::string message;
    JsonValue toJson() const;
};

struct DataQualityReport {
    std::vector<DataQualityFinding> findings;
    std::size_t listingCount{0};
    std::size_t userCount{0};
    std::size_t reportCount{0};
    std::size_t reviewCount{0};
    std::size_t threadCount{0};
    JsonValue toJson() const;
};

class DataQualityAuditor {
public:
    DataQualityReport audit(const MarketplaceRepository& repo) const;
    void auditListings(const MarketplaceRepository& repo, DataQualityReport& report) const;
    void auditReports(const MarketplaceRepository& repo, DataQualityReport& report) const;
    void auditReviews(const MarketplaceRepository& repo, DataQualityReport& report) const;
    void auditThreads(const MarketplaceRepository& repo, DataQualityReport& report) const;
    void auditJsonShape(const JsonValue& root, DataQualityReport& report) const;
};

} // namespace sokomoja
