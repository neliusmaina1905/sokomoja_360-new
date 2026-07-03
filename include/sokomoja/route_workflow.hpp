#pragma once
#include "sokomoja/marketplace_repository.hpp"
#include "sokomoja/request.hpp"
#include "sokomoja/response.hpp"
#include "sokomoja/router.hpp"
#include <string>

namespace sokomoja {

struct RouteWorkflowTrace {
    std::string routeName;
    std::vector<std::string> stages;
    ValidationResult validation;
    JsonValue payload;
    JsonValue toJson() const;
};

class RouteWorkflowEngine {
public:
    explicit RouteWorkflowEngine(MarketplaceRepository repository = {});
    Response handle(Request request);
    const MarketplaceRepository& repository() const { return repository_; }
    MarketplaceRepository& repository() { return repository_; }
    RouteWorkflowTrace trace(Request request);
private:
    MarketplaceRepository repository_;
    Router router_;

    Response handleListingRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace);
    Response handleAdminRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace);
    Response handleReportRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace);
    Response handleMessageRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace);
    Response handleReviewRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace);
    Response handleUploadRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace);
    Response handleMigrationRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace);
    Response handleVerificationRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace);
};

} // namespace sokomoja
