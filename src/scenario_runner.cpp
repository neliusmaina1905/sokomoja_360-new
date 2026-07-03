#include "sokomoja/scenario_runner.hpp"
#include "sokomoja/message_review_workflow.hpp"
#include "sokomoja/migration_workflow.hpp"
#include "sokomoja/route_workflow.hpp"
#include "sokomoja/search_planner.hpp"
#include "sokomoja/upload_pipeline.hpp"
#include "sokomoja/verification_workflow.hpp"
#include "sokomoja/util.hpp"

namespace sokomoja {

JsonValue ScenarioFailure::toJson() const {
    JsonValue::object_type obj;
    obj["group"] = JsonValue(group);
    obj["name"] = JsonValue(name);
    obj["expected"] = JsonValue(expected);
    obj["observed"] = JsonValue(observed);
    return JsonValue(obj);
}

JsonValue ScenarioRunSummary::toJson() const {
    JsonValue::array_type failureArray;
    for (const auto& failure : failures) failureArray.emplace_back(failure.toJson());
    JsonValue::object_type obj;
    obj["routeCases"] = JsonValue(static_cast<double>(routeCases));
    obj["uploadCases"] = JsonValue(static_cast<double>(uploadCases));
    obj["searchCases"] = JsonValue(static_cast<double>(searchCases));
    obj["verificationCases"] = JsonValue(static_cast<double>(verificationCases));
    obj["migrationCases"] = JsonValue(static_cast<double>(migrationCases));
    obj["messageReviewCases"] = JsonValue(static_cast<double>(messageReviewCases));
    obj["failures"] = JsonValue(failureArray);
    obj["ok"] = JsonValue(failures.empty());
    return JsonValue(obj);
}

MarketplaceRepository scenarioRepository() {
    MarketplaceRepository repo;
    SellerProfile seller;
    seller.user.id = "seller-a";
    seller.user.name = "Seller A";
    seller.user.email = "seller@example.test";
    seller.user.role = "seller";
    seller.shopName = "Scenario Farm";
    seller.verified = true;
    repo.sellers.push_back(seller);
    BuyerProfile buyer;
    buyer.user.id = "buyer-a";
    buyer.user.name = "Buyer A";
    buyer.user.email = "buyer@example.test";
    buyer.user.role = "buyer";
    repo.buyers.push_back(buyer);
    for (int i = 0; i < 12; ++i) {
        Listing listing;
        listing.id = i == 0 ? "listing-a" : (i == 1 ? "listing-b" : "listing-" + std::to_string(i));
        listing.sellerId = "seller-a";
        listing.title = (i % 2 == 0 ? "Fresh maize" : "Clean beans") + std::string(" scenario ") + std::to_string(i);
        listing.description = "Scenario listing with enough detail for query matching and sanitizer traversal";
        listing.category = i % 2 == 0 ? "maize" : "beans";
        listing.county = i % 3 == 0 ? "Baringo" : (i % 3 == 1 ? "Nakuru" : "Lamu");
        listing.price = 100.0 + i * 50;
        listing.quantity = 5 + i;
        listing.status = i % 5 == 0 ? ListingStatus::Pending : ListingStatus::Active;
        listing.views = i * 3;
        repo.listings.push_back(listing);
    }
    Report report;
    report.id = "report-a";
    report.listingId = "listing-a";
    report.sellerId = "seller-a";
    report.reporterId = "buyer-a";
    report.reason = "fraud";
    report.severity = 5;
    repo.reports.push_back(report);
    Review review;
    review.id = "review-a";
    review.listingId = "listing-a";
    review.sellerId = "seller-a";
    review.buyerId = "buyer-a";
    review.rating = 4;
    review.comment = "Good scenario review";
    repo.reviews.push_back(review);
    MessageThread thread;
    thread.id = "thread-a";
    thread.buyerId = "buyer-a";
    thread.sellerId = "seller-a";
    thread.listingId = "listing-a";
    Message message;
    message.id = "message-a";
    message.fromUserId = "buyer-a";
    message.toUserId = "seller-a";
    message.listingId = "listing-a";
    message.body = "Scenario message";
    thread.messages.push_back(message);
    repo.threads.push_back(thread);
    return repo;
}

ScenarioRunner::ScenarioRunner() : repository_(scenarioRepository()) {}
ScenarioRunner::ScenarioRunner(MarketplaceRepository repository) : repository_(std::move(repository)) {}

ScenarioRunSummary ScenarioRunner::runAll() const {
    ScenarioRunSummary summary;
    runRoutes(summary);
    runUploads(summary);
    runSearches(summary);
    runVerifications(summary);
    runMigrations(summary);
    runMessageReviews(summary);
    return summary;
}

static AuthContext authFor(const std::string& role, const std::string& actorId) {
    if (role == "admin") return AuthContext::admin(actorId);
    if (role == "seller") return AuthContext::seller(actorId);
    if (role == "buyer") return AuthContext::buyer(actorId);
    return AuthContext::guest();
}

void ScenarioRunner::runRoutes(ScenarioRunSummary& summary) const {
    for (const auto& scenario : routeScenarios()) {
        summary.routeCases++;
        RouteWorkflowEngine engine(repository_);
        Request request = Request::route(scenario.method, scenario.path, scenario.body);
        request.auth = authFor(scenario.role, scenario.actorId);
        Response response = engine.handle(request);
        if (response.routeName != scenario.expectedRoute) {
            summary.failures.push_back({"route", scenario.path, scenario.expectedRoute, response.routeName});
        }
        if (scenario.expectedOk && response.status >= 500) {
            summary.failures.push_back({"route", scenario.path, "non-5xx", std::to_string(response.status)});
        }
    }
}

void ScenarioRunner::runUploads(ScenarioRunSummary& summary) const {
    UploadPipeline pipeline;
    for (const auto& scenario : uploadScenarios()) {
        summary.uploadCases++;
        MediaMetadata media;
        media.filename = scenario.filename;
        media.mimeType = scenario.mimeType;
        media.sizeBytes = scenario.sizeBytes;
        media.path = scenario.path;
        media.checksum = scenario.checksum;
        auto result = pipeline.processOne(media, MediaKind::Unknown);
        if (mediaKindName(result.decision.kind) != scenario.expectedKind && scenario.expectedKind != "unknown") {
            summary.failures.push_back({"upload", scenario.filename, scenario.expectedKind, mediaKindName(result.decision.kind)});
        }
        if (scenario.expectedOk && !result.decision.validation.ok() && result.risk == UploadRisk::Quarantine) {
            summary.failures.push_back({"upload", scenario.filename, "accepted-or-review", result.decision.validation.summary()});
        }
    }
}

void ScenarioRunner::runSearches(ScenarioRunSummary& summary) const {
    SearchPlanner planner;
    for (const auto& scenario : searchScenarios()) {
        summary.searchCases++;
        auto plan = planner.build(scenario.query);
        auto results = planner.execute(repository_.listings, plan);
        if (results.size() < scenario.minMatches) {
            summary.failures.push_back({"search", scenario.query, std::to_string(scenario.minMatches), std::to_string(results.size())});
        }
        if (scenario.expectWarning && plan.warnings.empty()) {
            bool constraintWarned = false;
            for (const auto& c : plan.constraints) if (c.validation.hasWarnings() || c.validation.errorCount() > 0) constraintWarned = true;
            if (!constraintWarned) summary.failures.push_back({"search", scenario.query, "warning", "none"});
        }
    }
}

void ScenarioRunner::runVerifications(ScenarioRunSummary& summary) const {
    VerificationWorkflow workflow;
    for (const auto& scenario : verificationScenarios()) {
        summary.verificationCases++;
        VerificationRequest request;
        request.sellerId = scenario.sellerId;
        request.documentType = scenario.documentType;
        request.front.filename = scenario.frontName;
        request.front.mimeType = scenario.frontMime;
        request.front.sizeBytes = scenario.frontSize;
        request.back.filename = scenario.backName;
        request.back.mimeType = scenario.backMime;
        request.back.sizeBytes = scenario.backSize;
        auto result = workflow.evaluate(request);
        if (scenario.expectedOk && !result.validation.ok()) {
            summary.failures.push_back({"verification", scenario.frontName, "ok", result.validation.summary()});
        }
    }
}

void ScenarioRunner::runMigrations(ScenarioRunSummary& summary) const {
    MigrationWorkflow workflow;
    for (const auto& scenario : migrationScenarios()) {
        summary.migrationCases++;
        auto result = workflow.migrate(std::string_view(scenario.userJson));
        if (result.migrated.empty()) {
            summary.failures.push_back({"migration", scenario.expectedPlatform, "migrated-record", "empty"});
        }
        if (!scenario.expectedPlatform.empty() && result.platformCounts.empty()) {
            summary.failures.push_back({"migration", scenario.expectedPlatform, "platform-count", "empty"});
        }
    }
}

void ScenarioRunner::runMessageReviews(ScenarioRunSummary& summary) const {
    MessageReviewWorkflow workflow;
    for (const auto& scenario : messageReviewScenarios()) {
        summary.messageReviewCases++;
        JsonValue result = workflow.parseAndSummarize(scenario.json);
        if (result.contains("error")) {
            summary.failures.push_back({"message_review", scenario.json.substr(0, 24), "parsed", result["error"].asString()});
        }
        if (scenario.expectModeration && result["reviews"].isArray() && result["reviews"].asArray().empty()) {
            summary.failures.push_back({"message_review", "review", "moderation-result", "empty"});
        }
        if (scenario.expectThreadWarning && result["threads"].isArray() && result["threads"].asArray().empty()) {
            summary.failures.push_back({"message_review", "thread", "thread-health", "empty"});
        }
    }
}

} // namespace sokomoja
