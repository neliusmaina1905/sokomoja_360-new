#include "sokomoja/route_workflow.hpp"
#include "sokomoja/data_quality.hpp"
#include "sokomoja/message_review_workflow.hpp"
#include "sokomoja/migration_workflow.hpp"
#include "sokomoja/report_workflow.hpp"
#include "sokomoja/search_planner.hpp"
#include "sokomoja/upload_pipeline.hpp"
#include "sokomoja/verification_workflow.hpp"
#include "sokomoja/util.hpp"

namespace sokomoja {

JsonValue RouteWorkflowTrace::toJson() const {
    JsonValue::array_type stageArray;
    for (const auto& stage : stages) stageArray.emplace_back(stage);
    JsonValue::object_type obj;
    obj["routeName"] = JsonValue(routeName);
    obj["stages"] = JsonValue(stageArray);
    obj["validation"] = JsonValue(validation.summary());
    obj["payload"] = payload;
    return JsonValue(obj);
}

RouteWorkflowEngine::RouteWorkflowEngine(MarketplaceRepository repository) : repository_(std::move(repository)) {}

RouteWorkflowTrace RouteWorkflowEngine::trace(Request request) {
    RouteWorkflowTrace trace;
    trace.stages.push_back("resolve_route");
    Response resolved = router_.dispatch(request);
    trace.routeName = resolved.routeName;
    if (!resolved.ok()) {
        trace.validation.error("route.not_found", request.path, resolved.body);
        trace.payload = JsonValue(resolved.body);
        return trace;
    }
    trace.stages.push_back("dispatch_workflow");
    Response response = handle(std::move(request));
    trace.routeName = response.routeName;
    trace.payload = JsonValue(response.body);
    if (!response.ok()) trace.validation.error("route.response.error", trace.routeName, response.body);
    return trace;
}

Response RouteWorkflowEngine::handle(Request request) {
    RouteWorkflowTrace trace;
    trace.stages.push_back("resolve_route");
    Response resolved = router_.dispatch(request);
    std::string routeName = resolved.routeName;
    if (!resolved.ok()) return resolved;
    trace.routeName = routeName;
    if (routeName.find("admin.") == 0) return handleAdminRoute(request, routeName, trace);
    if (routeName.find("listings.upload") == 0 || routeName.find("seller.upload") == 0) return handleUploadRoute(request, routeName, trace);
    if (routeName.find("listings.report") == 0 || routeName.find("admin.reports") == 0) return handleReportRoute(request, routeName, trace);
    if (routeName.find("messages.") == 0) return handleMessageRoute(request, routeName, trace);
    if (routeName.find("reviews.") == 0 || routeName.find("listings.reviews") == 0) return handleReviewRoute(request, routeName, trace);
    if (routeName.find("migration.") == 0) return handleMigrationRoute(request, routeName, trace);
    if (routeName.find("verification.") == 0) return handleVerificationRoute(request, routeName, trace);
    if (routeName.find("listings.") == 0 || routeName.find("seller.") == 0) return handleListingRoute(request, routeName, trace);
    return Response::json(200, dumpJson(trace.toJson()), routeName);
}

Response RouteWorkflowEngine::handleListingRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace) {
    trace.stages.push_back("listing_workflow");
    try {
        if (routeName == "listings.all" || routeName == "listings.index") {
            SearchPlanner planner;
            auto plan = planner.build(request.query);
            auto listings = planner.execute(repository_.listings, plan);
            JsonValue::array_type array;
            for (const auto& listing : listings) array.emplace_back(listing.toJson());
            trace.payload = JsonValue(array);
            return Response::json(200, dumpJson(trace.toJson()), routeName);
        }
        if (routeName == "listings.seller_info") {
            JsonValue::array_type sellers;
            for (const auto& seller : repository_.sellers) sellers.emplace_back(seller.toJson());
            trace.payload = JsonValue(sellers);
            return Response::json(200, dumpJson(trace.toJson()), routeName);
        }
        if (routeName == "listings.detail") {
            std::string id = request.params.count("id") ? request.params.at("id") : util::basename(request.path);
            auto mutation = repository_.recordListingView(id, request.auth);
            trace.validation.merge(mutation.validation);
            trace.payload = mutation.object;
            return Response::json(mutation.changed ? 200 : 404, dumpJson(trace.toJson()), routeName);
        }
        if (routeName == "listings.create" || routeName == "seller.create_listing") {
            Listing listing = listingFromJsonText(request.body.empty() ? "{}" : request.body);
            auto mutation = repository_.createListing(listing, request.auth);
            trace.validation.merge(mutation.validation);
            trace.payload = mutation.toJson();
            return Response::json(mutation.changed ? 201 : 422, dumpJson(trace.toJson()), routeName);
        }
        if (routeName == "listings.update") {
            JsonValue body = request.body.empty() ? JsonValue::object_type{} : parseJson(request.body);
            std::string id = body["id"].asString(body["listingId"].asString());
            auto mutation = repository_.updateListing(id, body, request.auth);
            trace.validation.merge(mutation.validation);
            trace.payload = mutation.toJson();
            return Response::json(mutation.changed ? 200 : 422, dumpJson(trace.toJson()), routeName);
        }
        if (routeName == "listings.delete") {
            JsonValue body = request.body.empty() ? JsonValue::object_type{} : parseJson(request.body);
            auto mutation = repository_.deleteListing(body["id"].asString(body["listingId"].asString()), request.auth);
            trace.validation.merge(mutation.validation);
            trace.payload = mutation.toJson();
            return Response::json(mutation.changed ? 200 : 422, dumpJson(trace.toJson()), routeName);
        }
    } catch (const std::exception& e) {
        return Response::text(400, std::string("listing workflow error: ") + e.what(), routeName);
    }
    return Response::json(200, dumpJson(trace.toJson()), routeName);
}

Response RouteWorkflowEngine::handleAdminRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace) {
    trace.stages.push_back("admin_authorization");
    if (!request.auth.isAdmin()) {
        trace.validation.error("admin.auth.required", "auth", "admin route requires admin auth context");
        return Response::json(403, dumpJson(trace.toJson()), routeName);
    }
    trace.stages.push_back("admin_route_workflow");
    if (routeName == "admin.analytics" || routeName == "admin.analytics.advanced" || routeName == "admin.all") {
        DataQualityAuditor auditor;
        JsonValue::object_type obj;
        obj["analytics"] = repository_.analytics().toJson();
        obj["quality"] = auditor.audit(repository_).toJson();
        obj["repository"] = repository_.toJson();
        trace.payload = JsonValue(obj);
        return Response::json(200, dumpJson(trace.toJson()), routeName);
    }
    if (routeName == "admin.listings.index") {
        JsonValue::array_type array;
        for (const auto& listing : repository_.listings) array.emplace_back(listing.toJson());
        trace.payload = JsonValue(array);
        return Response::json(200, dumpJson(trace.toJson()), routeName);
    }
    if (routeName == "admin.reports.index") {
        ReportWorkflow workflow;
        JsonValue::array_type reportsJson;
        for (const auto& report : repository_.reports) reportsJson.emplace_back(report.toJson());
        JsonValue::object_type obj;
        obj["reports"] = JsonValue(reportsJson);
        obj["sellerRisk"] = [&](){ JsonValue::array_type a; for (const auto& s : workflow.rankSellers(repository_.reports)) a.emplace_back(s.toJson()); return JsonValue(a); }();
        trace.payload = JsonValue(obj);
        return Response::json(200, dumpJson(trace.toJson()), routeName);
    }
    return Response::json(200, dumpJson(trace.toJson()), routeName);
}

Response RouteWorkflowEngine::handleReportRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace) {
    trace.stages.push_back("report_workflow");
    ReportWorkflow workflow;
    auto summary = workflow.ingestAndResolve(request.body.empty() ? "{}" : request.body, repository_, request.auth);
    trace.validation.merge(summary.validation);
    trace.payload = summary.toJson();
    return Response::json(summary.validation.ok() ? 200 : 422, dumpJson(trace.toJson()), routeName);
}

Response RouteWorkflowEngine::handleMessageRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace) {
    trace.stages.push_back("message_workflow");
    try {
        if (routeName == "messages.send") {
            Message message = messageFromJson(parseJson(request.body.empty() ? "{}" : request.body));
            auto mutation = repository_.sendMessage(message, request.auth);
            trace.validation.merge(mutation.validation);
            trace.payload = mutation.toJson();
            return Response::json(mutation.changed ? 201 : 422, dumpJson(trace.toJson()), routeName);
        }
        MessageReviewWorkflow workflow;
        trace.payload = workflow.parseAndSummarize(request.body.empty() ? dumpJson(repository_.toJson()) : request.body);
        return Response::json(200, dumpJson(trace.toJson()), routeName);
    } catch (const std::exception& e) {
        return Response::text(400, std::string("message workflow error: ") + e.what(), routeName);
    }
}

Response RouteWorkflowEngine::handleReviewRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace) {
    trace.stages.push_back("review_workflow");
    try {
        if (routeName == "reviews.create") {
            Review review = reviewFromJson(parseJson(request.body.empty() ? "{}" : request.body));
            auto mutation = repository_.createReview(review, request.auth);
            trace.validation.merge(mutation.validation);
            trace.payload = mutation.toJson();
            return Response::json(mutation.changed ? 201 : 422, dumpJson(trace.toJson()), routeName);
        }
        MessageReviewWorkflow workflow;
        JsonValue::array_type decisions;
        for (const auto& decision : workflow.moderateReviews(repository_.reviews)) decisions.emplace_back(decision.toJson());
        trace.payload = JsonValue(decisions);
        return Response::json(200, dumpJson(trace.toJson()), routeName);
    } catch (const std::exception& e) {
        return Response::text(400, std::string("review workflow error: ") + e.what(), routeName);
    }
}

Response RouteWorkflowEngine::handleUploadRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace) {
    trace.stages.push_back("upload_pipeline");
    UploadPipeline pipeline;
    auto report = pipeline.processBatch(request.body, routeName.find("seller") != std::string::npos ? MediaKind::Image : MediaKind::Unknown);
    trace.validation.merge(report.validation);
    trace.payload = report.toJson();
    return Response::json(report.validation.ok() ? 200 : 422, dumpJson(trace.toJson()), routeName);
}

Response RouteWorkflowEngine::handleMigrationRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace) {
    trace.stages.push_back("legacy_migration");
    MigrationWorkflow workflow;
    auto summary = workflow.migrate(std::string_view(request.body.empty() ? "{}" : request.body));
    trace.validation.merge(summary.validation);
    trace.payload = summary.toJson();
    return Response::json(summary.validation.ok() ? 200 : 422, dumpJson(trace.toJson()), routeName);
}

Response RouteWorkflowEngine::handleVerificationRoute(const Request& request, const std::string& routeName, RouteWorkflowTrace& trace) {
    trace.stages.push_back("verification_workflow");
    VerificationWorkflow workflow;
    auto result = workflow.evaluate(request.body);
    trace.validation.merge(result.validation);
    trace.payload = result.toJson();
    return Response::json(result.validation.ok() ? 200 : 422, dumpJson(trace.toJson()), routeName);
}

} // namespace sokomoja
