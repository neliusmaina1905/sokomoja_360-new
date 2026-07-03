#include "sokomoja/report_workflow.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>

namespace sokomoja {

JsonValue SellerRiskScore::toJson() const {
    JsonValue::array_type reasonArray;
    for (const auto& reason : reasons) reasonArray.emplace_back(reason);
    JsonValue::object_type obj;
    obj["sellerId"] = JsonValue(sellerId);
    obj["openReports"] = JsonValue(static_cast<double>(openReports));
    obj["severeReports"] = JsonValue(static_cast<double>(severeReports));
    obj["score"] = JsonValue(score);
    obj["reasons"] = JsonValue(reasonArray);
    return JsonValue(obj);
}

JsonValue ReportWorkflowSummary::toJson() const {
    JsonValue::array_type scoreArray;
    for (const auto& score : sellerScores) scoreArray.emplace_back(score.toJson());
    JsonValue::array_type mutationArray;
    for (const auto& mutation : mutations) mutationArray.emplace_back(mutation.toJson());
    JsonValue::object_type obj;
    obj["analytics"] = analytics.toJson();
    obj["sellerScores"] = JsonValue(scoreArray);
    obj["mutations"] = JsonValue(mutationArray);
    obj["validation"] = JsonValue(validation.summary());
    return JsonValue(obj);
}

std::vector<SellerRiskScore> ReportWorkflow::rankSellers(const std::vector<Report>& reports) const {
    std::map<std::string, SellerRiskScore> scores;
    for (const auto& report : reports) {
        std::string key = report.sellerId.empty() ? "unknown" : report.sellerId;
        auto& score = scores[key];
        score.sellerId = key;
        if (report.status == ReportStatus::Open || report.status == ReportStatus::Reviewing) {
            score.openReports++;
            score.score += 4.0;
        }
        if (report.severity >= 4) {
            score.severeReports++;
            score.score += 8.0;
            score.reasons.push_back("high severity report " + report.id);
        }
        if (report.reason == "fraud") {
            score.score += 6.0;
            score.reasons.push_back("fraud report " + report.id);
        } else if (report.reason == "spam" || report.reason == "duplicate") {
            score.score += 2.0;
        } else if (report.reason == "offensive") {
            score.score += 5.0;
        }
        if (report.status == ReportStatus::Resolved) score.score -= 1.0;
    }
    std::vector<SellerRiskScore> out;
    for (auto& [id, score] : scores) {
        if (score.reasons.empty() && score.openReports > 0) score.reasons.push_back("open report volume");
        out.push_back(score);
    }
    std::sort(out.begin(), out.end(), [](const SellerRiskScore& a, const SellerRiskScore& b) {
        if (a.score == b.score) return a.sellerId < b.sellerId;
        return a.score > b.score;
    });
    return out;
}

RepositoryMutationResult ReportWorkflow::resolveByPolicy(MarketplaceRepository& repo, const std::string& reportId, const AuthContext& actor) const {
    Report* report = repo.findReport(reportId);
    if (!report) {
        RepositoryMutationResult result;
        result.action = "resolve_by_policy";
        result.id = reportId;
        result.validation.error("report.policy.not_found", "reportId", "report not found");
        return result;
    }
    ReportStatus target = ReportStatus::Reviewing;
    std::string details = "policy moved report to review";
    if (report->severity >= 5 || report->reason == "fraud") {
        target = ReportStatus::Resolved;
        details = "policy resolved high-risk report for admin follow-up";
    } else if (report->reason == "duplicate" && report->severity <= 2) {
        target = ReportStatus::Dismissed;
        details = "policy dismissed low-severity duplicate report";
    }
    return repo.resolveReport(reportId, target, actor, details);
}

ReportWorkflowSummary ReportWorkflow::ingestAndResolve(std::string_view reportJson, MarketplaceRepository& repo, const AuthContext& actor) const {
    ReportWorkflowSummary summary;
    try {
        auto parsedReports = reportsFromJsonText(reportJson);
        for (auto& report : parsedReports) {
            auto submit = repo.submitReport(report, actor.isAdmin() ? AuthContext::buyer(report.reporterId.empty() ? "reporter" : report.reporterId) : actor);
            summary.validation.merge(submit.validation);
            summary.mutations.push_back(submit);
            if (submit.changed && actor.isAdmin()) {
                auto policyResult = resolveByPolicy(repo, submit.id, actor);
                summary.validation.merge(policyResult.validation);
                summary.mutations.push_back(policyResult);
            }
        }
    } catch (const std::exception& e) {
        summary.validation.error("report.workflow.parse", "body", e.what());
    }
    summary.analytics = repo.analytics();
    summary.sellerScores = rankSellers(repo.reports);
    return summary;
}

} // namespace sokomoja
