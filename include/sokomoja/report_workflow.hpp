#pragma once
#include "sokomoja/analytics.hpp"
#include "sokomoja/marketplace_repository.hpp"
#include <map>
#include <string>
#include <vector>

namespace sokomoja {

struct SellerRiskScore {
    std::string sellerId;
    int openReports{0};
    int severeReports{0};
    double score{0.0};
    std::vector<std::string> reasons;
    JsonValue toJson() const;
};

struct ReportWorkflowSummary {
    AnalyticsSummary analytics;
    std::vector<SellerRiskScore> sellerScores;
    std::vector<RepositoryMutationResult> mutations;
    ValidationResult validation;
    JsonValue toJson() const;
};

class ReportWorkflow {
public:
    ReportWorkflowSummary ingestAndResolve(std::string_view reportJson, MarketplaceRepository& repo, const AuthContext& actor) const;
    std::vector<SellerRiskScore> rankSellers(const std::vector<Report>& reports) const;
    RepositoryMutationResult resolveByPolicy(MarketplaceRepository& repo, const std::string& reportId, const AuthContext& actor) const;
};

} // namespace sokomoja
