#include "sokomoja/review.hpp"
#include "sokomoja/util.hpp"

namespace sokomoja {

ValidationResult Review::validate() const {
    ValidationResult r;
    if (listingId.empty()) r.error("review.listing.empty", "listingId", "listing id is required");
    if (sellerId.empty()) r.warning("review.seller.empty", "sellerId", "seller id may be inferred from listing during migration");
    if (buyerId.empty()) r.error("review.buyer.empty", "buyerId", "buyer id is required");
    if (rating < 1 || rating > 5) r.error("review.rating.range", "rating", "rating must be between 1 and 5");
    if (comment.size() > 4000) r.warning("review.comment.long", "comment", "review comment is unusually long");
    return r;
}

JsonValue Review::toJson() const {
    JsonValue::object_type obj;
    obj["id"] = JsonValue(id); obj["listingId"] = JsonValue(listingId); obj["sellerId"] = JsonValue(sellerId);
    obj["buyerId"] = JsonValue(buyerId); obj["rating"] = JsonValue(static_cast<double>(rating)); obj["comment"] = JsonValue(comment); obj["hidden"] = JsonValue(hidden);
    return JsonValue(obj);
}

Review reviewFromJson(const JsonValue& value) {
    if (!value.isObject()) throw ParseError("review must be object");
    Review r;
    r.id = value["id"].asString(value["_id"].asString());
    r.listingId = value["listingId"].asString(value["listing"].asString());
    r.sellerId = value["sellerId"].asString(value["seller"].asString());
    r.buyerId = value["buyerId"].asString(value["userId"].asString(value["buyer"].asString()));
    r.rating = static_cast<int>(value["rating"].asNumber(value["stars"].asNumber(0)));
    r.comment = util::compactWhitespace(value["comment"].asString(value["message"].asString()));
    r.hidden = value["hidden"].asBool(value["deleted"].asBool(false));
    return r;
}

std::vector<Review> reviewsFromJsonText(std::string_view input) {
    JsonValue root = parseJson(input);
    std::vector<Review> out;
    if (root.isArray()) for (const auto& item : root.asArray()) out.push_back(reviewFromJson(item));
    else if (root["reviews"].isArray()) for (const auto& item : root["reviews"].asArray()) out.push_back(reviewFromJson(item));
    else if (root.isObject()) out.push_back(reviewFromJson(root));
    else throw ParseError("review JSON must be object or array");
    return out;
}

} // namespace sokomoja
