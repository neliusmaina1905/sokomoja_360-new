#include "sokomoja/app.hpp"
#include "sokomoja/analytics.hpp"
#include "sokomoja/migration.hpp"
#include "sokomoja/search_query.hpp"
#include "sokomoja/upload_processor.hpp"
#include "sokomoja/verification.hpp"
#include <fstream>
#include <sstream>

namespace sokomoja {
namespace {
std::string readFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw NotFoundError("unable to open input file: " + path);
    std::ostringstream ss; ss << in.rdbuf(); return ss.str();
}
}

Application::Application(std::filesystem::path dataRoot) : dataRoot_(std::move(dataRoot)) {}

Response Application::route(std::string method, std::string path, std::string body) const {
    return router_.dispatch(Request::route(std::move(method), std::move(path), std::move(body)));
}

std::string Application::runCommand(const std::vector<std::string>& args) const {
    if (args.empty()) return "usage: sokomoja_native <route|validate-upload|search|analytics|verify-doc|migrate-social> ...";
    if (args[0] == "route") {
        if (args.size() < 3) return "usage: route METHOD PATH [body-file]";
        std::string body = args.size() >= 4 ? readFile(args[3]) : "";
        Response r = route(args[1], args[2], body);
        return std::to_string(r.status) + " " + r.routeName + "\n" + r.body;
    }
    if (args[0] == "validate-upload") {
        if (args.size() < 4) return "usage: validate-upload FILENAME MIME SIZE";
        MediaMetadata m; m.filename = args[1]; m.mimeType = args[2]; m.sizeBytes = std::stoll(args[3]);
        auto d = UploadProcessor{}.process(m);
        return d.validation.summary() + "\nstorage=" + d.normalizedStoragePath;
    }
    if (args[0] == "search") {
        if (args.size() < 2) return "usage: search QUERY";
        auto q = parseSearchQuery(args[1]);
        auto v = q.validate();
        JsonStore store(dataRoot_);
        auto listings = listingsFromJsonText(dumpJson(JsonValue(store.readArray("seed_listings.json"))));
        auto matches = applySearchQuery(listings, q);
        return v.summary() + "\nmatched=" + std::to_string(matches.size());
    }
    if (args[0] == "analytics") {
        std::string path = args.size() >= 2 ? args[1] : (dataRoot_ / "seed_reports.json").string();
        auto reports = reportsFromJsonText(readFile(path));
        return dumpJson(aggregateReports(reports).toJson(), 2);
    }
    if (args[0] == "verify-doc") {
        if (args.size() < 4) return "usage: verify-doc FRONT BACK TYPE";
        auto req = makeVerificationRequest(args[1], args[2], args[3]);
        return req.validate().summary();
    }
    if (args[0] == "migrate-social") {
        if (args.size() < 2) return "usage: migrate-social FILE";
        auto records = migrateUsersSocialRecords(readFile(args[1]));
        JsonValue::array_type arr; for (const auto& r : records) arr.push_back(r.toJson());
        return dumpJson(JsonValue(arr), 2);
    }
    return "unknown command: " + args[0];
}

} // namespace sokomoja
