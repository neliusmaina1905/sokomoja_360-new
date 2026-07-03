#include "sokomoja/router.hpp"
#include "sokomoja/analytics.hpp"
#include "sokomoja/listing.hpp"
#include "sokomoja/message_thread.hpp"
#include "sokomoja/migration.hpp"
#include "sokomoja/report.hpp"
#include "sokomoja/review.hpp"
#include "sokomoja/search_query.hpp"
#include "sokomoja/upload_processor.hpp"
#include "sokomoja/verification.hpp"
#include "sokomoja/util.hpp"
#include <sstream>

namespace sokomoja {
namespace {
Response routeJson(const Request& req, const std::string& name) {
    JsonValue::object_type obj;
    obj["route"] = JsonValue(name);
    obj["method"] = JsonValue(req.method);
    obj["path"] = JsonValue(req.path);
    JsonValue::object_type params;
    for (const auto& [k,v] : req.params) params[k] = JsonValue(v);
    obj["params"] = JsonValue(params);
    return Response::json(200, dumpJson(JsonValue(obj)), name);
}

Response parseBodyRoute(const Request& req, const std::string& name) {
    try {
        if (name.find("listing") != std::string::npos && !req.body.empty()) {
            auto listings = listingsFromJsonText(req.body);
            ValidationResult vr;
            for (const auto& l : listings) vr.merge(l.validate());
            return Response::json(vr.ok() ? 200 : 422, "{\"route\":\"" + name + "\",\"parsed\":" + std::to_string(listings.size()) + ",\"validation\":" + JsonValue(vr.summary()).asString() + "}", name);
        }
        if (name.find("report") != std::string::npos && !req.body.empty()) {
            auto reports = reportsFromJsonText(req.body);
            auto summary = aggregateReports(reports);
            return Response::json(200, dumpJson(summary.toJson()), name);
        }
        if (name.find("review") != std::string::npos && !req.body.empty()) {
            auto reviews = reviewsFromJsonText(req.body);
            ValidationResult vr; for (const auto& r : reviews) vr.merge(r.validate());
            return Response::text(vr.ok() ? 200 : 422, vr.summary(), name);
        }
        if (name.find("message") != std::string::npos && !req.body.empty()) {
            auto threads = threadsFromJsonText(req.body);
            ValidationResult vr; for (const auto& t : threads) vr.merge(t.validate());
            return Response::text(vr.ok() ? 200 : 422, vr.summary(), name);
        }
    } catch (const std::exception& e) {
        return Response::text(400, std::string("parse error: ") + e.what(), name);
    }
    return routeJson(req, name);
}
}

Router::Router() { registerRoutes(); }

Response Router::dispatch(Request request) const {
    auto match = table_.resolve(request);
    if (!match) return Response::text(404, "route not found: " + request.method + " " + request.path, "not_found");
    request.params = match->params;
    Response r = match->handler(request);
    if (r.routeName.empty()) r.routeName = match->name;
    return r;
}

void Router::registerRoutes() {
    auto add = [&](std::string method, std::string pattern, std::string name) {
        table_.add(method, pattern, name, [name](const Request& req){ return parseBodyRoute(req, name); });
    };

    // Admin routes stay explicit so they cannot fall through to public listing patterns.
    add("GET", "/api/admin/listings", "admin.listings.index");
    add("GET", "/api/admin/all", "admin.all");
    add("GET", "/api/admin/listings/{listingId}", "admin.listings.detail");
    add("DELETE", "/api/admin/delete", "admin.delete");
    add("DELETE", "/api/admin/sellers/delete", "admin.sellers.delete");
    add("GET", "/api/admin/deletions/{id}", "admin.deletions.detail");
    add("GET", "/api/admin/reports", "admin.reports.index");
    add("POST", "/api/admin/reports/{reportId}", "admin.reports.resolve");
    add("GET", "/api/admin/analytics", "admin.analytics");
    add("GET", "/api/admin/analytics-advanced", "admin.analytics.advanced");
    add("GET", "/api/admin/buyers", "admin.buyers.index");
    add("GET", "/api/admin/buyers/{buyerId}", "admin.buyers.detail");
    add("GET", "/api/admin/sellers/{sellerId}", "admin.sellers.detail");

    // Static listing routes must beat dynamic /api/listings/{id}.
    add("GET", "/api/listings", "listings.index");
    add("GET", "/api/listings/all", "listings.all");
    add("POST", "/api/listings/create", "listings.create");
    add("POST", "/api/listings/update", "listings.update");
    add("DELETE", "/api/listings/delete", "listings.delete");
    add("POST", "/api/listings/upload", "listings.upload");
    add("GET", "/api/listings/seller-info", "listings.seller_info");
    add("GET", "/api/listings/{id}", "listings.detail");
    add("GET", "/api/listings/{id}/reviews", "listings.reviews");
    add("POST", "/api/listings/{id}/report", "listings.report");

    add("GET", "/api/seller/listings", "seller.listings");
    add("POST", "/api/seller/create-listing", "seller.create_listing");
    add("POST", "/api/seller/upload", "seller.upload");
    add("GET", "/api/seller/stats", "seller.stats");
    add("POST", "/api/verify-documents", "verification.submit");
    add("POST", "/api/auth/login", "auth.login");
    add("POST", "/api/auth/register", "auth.register");
    add("GET", "/api/auth/me", "auth.me");
    add("POST", "/api/messages/send", "messages.send");
    add("GET", "/api/messages/thread", "messages.thread");
    add("POST", "/api/reviews/create", "reviews.create");
    add("GET", "/api/reviews/by-seller", "reviews.by_seller");
    add("POST", "/api/migrate-social", "migration.social");
}

} // namespace sokomoja
