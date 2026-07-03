#include "sokomoja/search_query.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>

namespace sokomoja {

SearchQuery parseSearchQuery(std::string_view input) {
    SearchQuery q;
    q.raw = util::parseQueryMulti(input);
    auto one = [&](const std::string& key) -> std::string {
        auto it = q.raw.find(key);
        return it == q.raw.end() || it->second.empty() ? "" : it->second.back();
    };
    q.category = util::toLower(util::trim(one("category")));
    q.county = util::compactWhitespace(one("county"));
    q.sellerId = util::trim(one("sellerId"));
    q.text = util::toLower(util::compactWhitespace(one("q").empty() ? one("search") : one("q")));
    q.minPrice = util::parseDouble(one("minPrice"));
    q.maxPrice = util::parseDouble(one("maxPrice"));
    auto qty = util::parseInt64(one("minQuantity"));
    if (qty) q.minQuantity = static_cast<int>(*qty);
    std::string archived = util::toLower(one("includeArchived"));
    q.includeArchived = archived == "true" || archived == "1" || archived == "yes";
    return q;
}

ValidationResult SearchQuery::validate() const {
    ValidationResult r;
    if (minPrice && *minPrice < 0) r.error("search.min_price.negative", "minPrice", "minimum price cannot be negative");
    if (maxPrice && *maxPrice < 0) r.error("search.max_price.negative", "maxPrice", "maximum price cannot be negative");
    if (minPrice && maxPrice && *minPrice > *maxPrice) r.error("search.price.range", "minPrice", "minimum price is greater than maximum price");
    if (minQuantity && *minQuantity < 0) r.error("search.quantity.negative", "minQuantity", "minimum quantity cannot be negative");
    for (const auto& [key, values] : raw) {
        if (values.size() > 8) r.warning("search.repeated_key", key, "query has many repeated values for key");
    }
    return r;
}

bool SearchQuery::matches(const Listing& listing) const {
    if (!includeArchived && !listing.isVisible()) return false;
    if (!category.empty() && util::toLower(listing.category) != category) return false;
    if (!county.empty() && util::toLower(listing.county) != util::toLower(county)) return false;
    if (!sellerId.empty() && listing.sellerId != sellerId) return false;
    if (minPrice && listing.price < *minPrice) return false;
    if (maxPrice && listing.price > *maxPrice) return false;
    if (minQuantity && listing.quantity < *minQuantity) return false;
    if (!text.empty()) {
        std::string haystack = util::toLower(listing.title + " " + listing.description + " " + listing.category + " " + listing.county);
        if (haystack.find(text) == std::string::npos) return false;
    }
    return true;
}

std::vector<Listing> applySearchQuery(const std::vector<Listing>& listings, const SearchQuery& query) {
    std::vector<Listing> out;
    for (const auto& l : listings) if (query.matches(l)) out.push_back(l);
    std::sort(out.begin(), out.end(), [](const Listing& a, const Listing& b){
        if (a.status != b.status) return listingStatusName(a.status) < listingStatusName(b.status);
        return a.price < b.price;
    });
    return out;
}

} // namespace sokomoja
