#include "sokomoja/search_planner.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>
#include <cmath>

namespace sokomoja {

JsonValue QueryConstraint::toJson() const {
    JsonValue::array_type valuesJson;
    for (const auto& value : values) valuesJson.emplace_back(value);
    JsonValue::object_type obj;
    obj["field"] = JsonValue(field);
    obj["values"] = JsonValue(valuesJson);
    obj["repeated"] = JsonValue(repeated);
    obj["numeric"] = JsonValue(numeric);
    obj["validation"] = JsonValue(validation.summary());
    return JsonValue(obj);
}

JsonValue SearchPlan::toJson() const {
    JsonValue::array_type constraintsJson;
    for (const auto& c : constraints) constraintsJson.emplace_back(c.toJson());
    JsonValue::array_type warningsJson;
    for (const auto& w : warnings) warningsJson.emplace_back(w);
    JsonValue::object_type obj;
    obj["category"] = JsonValue(query.category);
    obj["county"] = JsonValue(query.county);
    obj["sellerId"] = JsonValue(query.sellerId);
    obj["text"] = JsonValue(query.text);
    obj["includeArchived"] = JsonValue(query.includeArchived);
    obj["sortField"] = JsonValue(sortField);
    obj["descending"] = JsonValue(descending);
    obj["constraints"] = JsonValue(constraintsJson);
    obj["warnings"] = JsonValue(warningsJson);
    return JsonValue(obj);
}

SearchPlan SearchPlanner::build(std::string_view queryText) const {
    SearchPlan plan;
    plan.query = parseSearchQuery(queryText);
    auto raw = util::parseQueryMulti(queryText);
    for (const auto& [key, values] : raw) {
        QueryConstraint c;
        c.field = key;
        c.values = values;
        c.repeated = values.size() > 1;
        c.numeric = key.find("Price") != std::string::npos || key.find("price") != std::string::npos || key == "minQuantity";
        if (c.repeated) c.validation.warning("search.repeated", key, "query parameter appears multiple times; last value is used by compatibility parser");
        if (c.numeric) {
            for (const auto& value : values) if (!util::parseDouble(value)) c.validation.error("search.numeric.invalid", key, "numeric parameter contains a non-number: " + value);
        }
        if (key == "sort" && !values.empty()) plan.sortField = util::toLower(values.back());
        if (key == "direction" && !values.empty()) plan.descending = util::toLower(values.back()) == "desc";
        if (key == "order" && !values.empty()) plan.descending = util::toLower(values.back()) == "desc";
        plan.constraints.push_back(c);
    }
    auto validation = plan.query.validate();
    for (const auto& issue : validation.issues) plan.warnings.push_back(issue.field + ":" + issue.message);
    if (plan.query.minPrice && plan.query.maxPrice && *plan.query.minPrice > *plan.query.maxPrice) plan.warnings.push_back("price range is inverted and will match no normal listing");
    if (plan.sortField != "relevance" && plan.sortField != "price" && plan.sortField != "views" && plan.sortField != "quantity") plan.warnings.push_back("unknown sort field retained but ignored");
    return plan;
}

static bool containsFolded(const std::string& haystack, const std::string& needle) {
    return util::toLower(haystack).find(util::toLower(needle)) != std::string::npos;
}

double SearchPlanner::scoreListing(const Listing& listing, const SearchPlan& plan) const {
    double score = 0.0;
    if (!plan.query.category.empty() && util::toLower(listing.category) == util::toLower(plan.query.category)) score += 5.0;
    if (!plan.query.county.empty() && util::toLower(listing.county) == util::toLower(plan.query.county)) score += 3.0;
    if (!plan.query.sellerId.empty() && listing.sellerId == plan.query.sellerId) score += 2.0;
    if (!plan.query.text.empty()) {
        if (containsFolded(listing.title, plan.query.text)) score += 6.0;
        if (containsFolded(listing.description, plan.query.text)) score += 2.0;
    }
    score += std::min<double>(10.0, std::log1p(std::max<std::int64_t>(0, listing.views)));
    if (listing.isVisible()) score += 1.0;
    if (listing.archived) score -= 5.0;
    return score;
}

std::vector<std::string> SearchPlanner::explainMismatch(const Listing& listing, const SearchPlan& plan) const {
    std::vector<std::string> reasons;
    if (!plan.query.includeArchived && listing.archived) reasons.push_back("archived listing hidden by default");
    if (!plan.query.category.empty() && util::toLower(listing.category) != util::toLower(plan.query.category)) reasons.push_back("category differs");
    if (!plan.query.county.empty() && util::toLower(listing.county) != util::toLower(plan.query.county)) reasons.push_back("county differs");
    if (!plan.query.sellerId.empty() && listing.sellerId != plan.query.sellerId) reasons.push_back("seller differs");
    if (plan.query.minPrice && listing.price < *plan.query.minPrice) reasons.push_back("price below minimum");
    if (plan.query.maxPrice && listing.price > *plan.query.maxPrice) reasons.push_back("price above maximum");
    if (plan.query.minQuantity && listing.quantity < *plan.query.minQuantity) reasons.push_back("quantity below minimum");
    if (!plan.query.text.empty() && !containsFolded(listing.title, plan.query.text) && !containsFolded(listing.description, plan.query.text)) reasons.push_back("text not found in title or description");
    return reasons;
}

std::vector<Listing> SearchPlanner::execute(const std::vector<Listing>& listings, const SearchPlan& plan) const {
    std::vector<Listing> out;
    for (const auto& listing : listings) if (plan.query.matches(listing)) out.push_back(listing);
    std::sort(out.begin(), out.end(), [&](const Listing& a, const Listing& b) {
        if (plan.sortField == "price") return plan.descending ? a.price > b.price : a.price < b.price;
        if (plan.sortField == "views") return plan.descending ? a.views > b.views : a.views < b.views;
        if (plan.sortField == "quantity") return plan.descending ? a.quantity > b.quantity : a.quantity < b.quantity;
        double sa = scoreListing(a, plan);
        double sb = scoreListing(b, plan);
        if (sa == sb) return a.id < b.id;
        return plan.descending ? sa > sb : sa < sb;
    });
    return out;
}

} // namespace sokomoja
