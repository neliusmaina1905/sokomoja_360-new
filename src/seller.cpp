#include "sokomoja/seller.hpp"
#include "sokomoja/util.hpp"

namespace sokomoja {

ValidationResult SellerProfile::validate() const {
    ValidationResult r = user.validate();
    if (shopName.empty()) r.warning("seller.shop.empty", "shopName", "seller shop name is missing");
    if (bio.size() > 2000) r.warning("seller.bio.long", "bio", "seller bio is unusually long");
    return r;
}

JsonValue SellerProfile::toJson() const {
    JsonValue root = user.toJson();
    root["shopName"] = JsonValue(shopName);
    root["bio"] = JsonValue(bio);
    root["verified"] = JsonValue(verified);
    JsonValue::object_type links;
    for (const auto& [k,v] : socialLinks) links[k] = JsonValue(v);
    root["socialLinks"] = JsonValue(links);
    return root;
}

SellerProfile sellerFromJson(const JsonValue& value) {
    SellerProfile s;
    s.user = userFromJson(value);
    s.user.role = "seller";
    s.shopName = util::compactWhitespace(value["shopName"].asString(value["businessName"].asString(value["store"].asString())));
    s.bio = util::compactWhitespace(value["bio"].asString(value["description"].asString()));
    s.verified = value["verified"].asBool(value["isVerified"].asBool(false));
    if (value["socialLinks"].isObject()) {
        for (const auto& [k,v] : value["socialLinks"].asObject()) s.socialLinks[k] = v.asString();
    }
    for (const auto& key : {"facebook", "instagram", "twitter", "x", "tiktok", "website"}) {
        if (value[key].isString()) s.socialLinks[key] = value[key].asString();
    }
    return s;
}

} // namespace sokomoja
