#pragma once
#include "sokomoja/search_query.hpp"
#include <map>
#include <string>
#include <vector>

namespace sokomoja {

struct QueryConstraint {
    std::string field;
    std::vector<std::string> values;
    bool repeated{false};
    bool numeric{false};
    ValidationResult validation;
    JsonValue toJson() const;
};

struct SearchPlan {
    SearchQuery query;
    std::vector<QueryConstraint> constraints;
    std::vector<std::string> warnings;
    std::string sortField{"relevance"};
    bool descending{false};
    JsonValue toJson() const;
};

class SearchPlanner {
public:
    SearchPlan build(std::string_view queryText) const;
    std::vector<Listing> execute(const std::vector<Listing>& listings, const SearchPlan& plan) const;
    double scoreListing(const Listing& listing, const SearchPlan& plan) const;
    std::vector<std::string> explainMismatch(const Listing& listing, const SearchPlan& plan) const;
};

} // namespace sokomoja
