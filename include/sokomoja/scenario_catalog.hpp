
#pragma once
#include "sokomoja/json_store.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace sokomoja {

struct RouteScenario {
    std::string method;
    std::string path;
    std::string body;
    std::string role;
    std::string actorId;
    std::string expectedRoute;
    bool expectedOk{true};
};

struct UploadScenario {
    std::string filename;
    std::string mimeType;
    std::int64_t sizeBytes{0};
    std::string path;
    std::string checksum;
    std::string expectedKind;
    bool expectedOk{true};
};

struct SearchScenario {
    std::string query;
    std::size_t minMatches{0};
    bool expectWarning{false};
};

struct VerificationScenario {
    std::string sellerId;
    std::string documentType;
    std::string frontName;
    std::string frontMime;
    std::int64_t frontSize{0};
    std::string backName;
    std::string backMime;
    std::int64_t backSize{0};
    bool expectedOk{true};
};

struct MigrationScenario {
    std::string userJson;
    std::string expectedPlatform;
    bool expectWarning{false};
};

struct MessageReviewScenario {
    std::string json;
    bool expectModeration{false};
    bool expectThreadWarning{false};
};

std::vector<RouteScenario> routeScenarios();
std::vector<UploadScenario> uploadScenarios();
std::vector<SearchScenario> searchScenarios();
std::vector<VerificationScenario> verificationScenarios();
std::vector<MigrationScenario> migrationScenarios();
std::vector<MessageReviewScenario> messageReviewScenarios();
JsonValue scenarioCatalogAsJson();

} // namespace sokomoja
