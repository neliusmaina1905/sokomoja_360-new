#pragma once
#include "sokomoja/errors.hpp"
#include "sokomoja/json_store.hpp"
#include <string>
#include <vector>

namespace sokomoja {

enum class ReportStatus { Open, Reviewing, Resolved, Dismissed };

struct Report {
    std::string id;
    std::string listingId;
    std::string sellerId;
    std::string reporterId;
    std::string reason;
    std::string details;
    int severity{1};
    ReportStatus status{ReportStatus::Open};

    ValidationResult validate() const;
    JsonValue toJson() const;
};

std::string reportStatusName(ReportStatus status);
ReportStatus parseReportStatus(const std::string& value);
Report reportFromJson(const JsonValue& value);
std::vector<Report> reportsFromJsonText(std::string_view input);

} // namespace sokomoja
