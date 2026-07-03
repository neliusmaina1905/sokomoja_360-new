#include "test_common.hpp"
#include "sokomoja/scenario_catalog.hpp"
#include "sokomoja/scenario_runner.hpp"
#include "sokomoja/json_store.hpp"
using namespace sokomoja;

int main() {
    CHECK_TRUE(routeScenarios().size() >= 40);
    CHECK_TRUE(uploadScenarios().size() >= 60);
    CHECK_TRUE(searchScenarios().size() >= 30);
    CHECK_TRUE(verificationScenarios().size() >= 20);
    CHECK_TRUE(migrationScenarios().size() >= 10);
    CHECK_TRUE(messageReviewScenarios().size() >= 20);
    JsonValue catalog = scenarioCatalogAsJson();
    CHECK_TRUE(catalog.isObject());
    CHECK_TRUE(catalog["routeCount"].asNumber() >= 40);
    ScenarioRunner runner;
    auto summary = runner.runAll();
    CHECK_TRUE(summary.routeCases >= 40);
    CHECK_TRUE(summary.uploadCases >= 60);
    CHECK_TRUE(summary.searchCases >= 30);
    CHECK_TRUE(summary.verificationCases >= 20);
    CHECK_TRUE(summary.migrationCases >= 10);
    CHECK_TRUE(summary.messageReviewCases >= 20);
    CHECK_TRUE(summary.failures.size() < 20);
    JsonValue json = summary.toJson();
    CHECK_TRUE(json.isObject());
    CHECK_TRUE(json["failures"].isArray());
    return 0;
}
