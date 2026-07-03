#include "sokomoja/buyer.hpp"

namespace sokomoja {

ValidationResult BuyerProfile::validate() const {
    ValidationResult r = user.validate();
    if (savedListings.size() > 1000) r.warning("buyer.saved.large", "savedListings", "buyer has a very large saved-listing set");
    return r;
}

JsonValue BuyerProfile::toJson() const {
    JsonValue root = user.toJson();
    JsonValue::array_type saved; for (const auto& id : savedListings) saved.emplace_back(id);
    JsonValue::array_type inquiries; for (const auto& id : inquiryIds) inquiries.emplace_back(id);
    root["savedListings"] = JsonValue(saved); root["inquiryIds"] = JsonValue(inquiries);
    return root;
}

BuyerProfile buyerFromJson(const JsonValue& value) {
    BuyerProfile b; b.user = userFromJson(value); b.user.role = "buyer";
    for (const auto& item : value["savedListings"].asArray()) b.savedListings.push_back(item.asString());
    for (const auto& item : value["inquiries"].asArray()) b.inquiryIds.push_back(item.asString());
    return b;
}

} // namespace sokomoja
