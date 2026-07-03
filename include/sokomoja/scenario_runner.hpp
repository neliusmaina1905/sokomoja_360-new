#pragma once
#include "sokomoja/scenario_catalog.hpp"
#include "sokomoja/marketplace_repository.hpp"
#include "sokomoja/json_store.hpp"
#include <string>
#include <vector>

namespace sokomoja {

struct ScenarioFailure {
    std::string group;
    std::string name;
    std::string expected;
    std::string observed;
    JsonValue toJson() const;
};

struct ScenarioRunSummary {
    std::size_t routeCases{0};
    std::size_t uploadCases{0};
    std::size_t searchCases{0};
    std::size_t verificationCases{0};
    std::size_t migrationCases{0};
    std::size_t messageReviewCases{0};
    std::vector<ScenarioFailure> failures;
    JsonValue toJson() const;
    bool ok() const { return failures.empty(); }
};

class ScenarioRunner {
public:
    ScenarioRunner();
    explicit ScenarioRunner(MarketplaceRepository repository);
    ScenarioRunSummary runAll() const;
    void runRoutes(ScenarioRunSummary& summary) const;
    void runUploads(ScenarioRunSummary& summary) const;
    void runSearches(ScenarioRunSummary& summary) const;
    void runVerifications(ScenarioRunSummary& summary) const;
    void runMigrations(ScenarioRunSummary& summary) const;
    void runMessageReviews(ScenarioRunSummary& summary) const;
    const MarketplaceRepository& repository() const { return repository_; }
private:
    MarketplaceRepository repository_;
};

MarketplaceRepository scenarioRepository();

} // namespace sokomoja
