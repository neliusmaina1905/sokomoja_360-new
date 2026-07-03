#pragma once
#include "sokomoja/errors.hpp"
#include "sokomoja/listing.hpp"
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace sokomoja {

struct SearchQuery {
    std::string category;
    std::string county;
    std::string sellerId;
    std::string text;
    std::optional<double> minPrice;
    std::optional<double> maxPrice;
    std::optional<int> minQuantity;
    bool includeArchived{false};
    std::map<std::string, std::vector<std::string>> raw;

    ValidationResult validate() const;
    bool matches(const Listing& listing) const;
};

SearchQuery parseSearchQuery(std::string_view input);
std::vector<Listing> applySearchQuery(const std::vector<Listing>& listings, const SearchQuery& query);

} // namespace sokomoja
