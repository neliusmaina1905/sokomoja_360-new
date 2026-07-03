#include "sokomoja/listing.hpp"
#include "sokomoja/upload_processor.hpp"
#include "sokomoja/util.hpp"
#include <set>

namespace sokomoja {

std::string listingStatusName(ListingStatus status) {
    switch (status) {
        case ListingStatus::Draft: return "draft";
        case ListingStatus::Pending: return "pending";
        case ListingStatus::Active: return "active";
        case ListingStatus::Archived: return "archived";
        case ListingStatus::Deleted: return "deleted";
        case ListingStatus::Rejected: return "rejected";
    }
    return "pending";
}

ListingStatus parseListingStatus(const std::string& status) {
    std::string s = util::toLower(util::trim(status));
    if (s == "draft") return ListingStatus::Draft;
    if (s == "active" || s == "approved" || s == "published") return ListingStatus::Active;
    if (s == "archived") return ListingStatus::Archived;
    if (s == "deleted") return ListingStatus::Deleted;
    if (s == "rejected") return ListingStatus::Rejected;
    return ListingStatus::Pending;
}

bool Listing::isVisible() const { return status == ListingStatus::Active && !archived; }
bool Listing::canEdit(const AuthContext& auth) const { return auth.canManageSeller(sellerId) && status != ListingStatus::Deleted; }

ValidationResult Listing::validate() const {
    ValidationResult result;
    static const std::set<std::string> knownCategories{"maize", "beans", "potatoes", "goats", "cattle", "vegetables", "fruits", "poultry", "dairy"};
    if (util::trim(id).empty()) result.warning("listing.id.empty", "id", "id may be assigned by persistence during create");
    if (util::trim(sellerId).empty()) result.error("listing.seller.empty", "sellerId", "seller id is required");
    if (util::compactWhitespace(title).size() < 3) result.error("listing.title.short", "title", "title is too short");
    if (util::compactWhitespace(description).size() < 5) result.warning("listing.description.short", "description", "description is short for a marketplace listing");
    if (price < 0) result.error("listing.price.negative", "price", "price cannot be negative");
    if (price == 0) result.warning("listing.price.zero", "price", "zero price is treated as negotiable legacy data");
    if (quantity < 0) result.error("listing.quantity.negative", "quantity", "quantity cannot be negative");
    if (!category.empty() && !knownCategories.count(util::toLower(category))) result.warning("listing.category.unknown", "category", "category is not in the curated list but may exist in legacy data");
    if (county.empty()) result.warning("listing.county.empty", "county", "county is missing; search filtering may not find it");

    MediaValidator validator;
    for (const auto& mediaItem : media) {
        result.merge(validator.validate(mediaItem, MediaKind::Unknown));
    }
    return result;
}

void Listing::applyPatch(const JsonValue& patch, const AuthContext& auth, ValidationResult& result) {
    if (!canEdit(auth)) {
        result.error("listing.ownership.denied", "sellerId", "current user cannot edit this listing");
        return;
    }
    if (!patch.isObject()) {
        result.error("listing.patch.invalid", "body", "patch must be a JSON object");
        return;
    }
    if (patch.contains("title")) title = util::compactWhitespace(patch["title"].asString(title));
    if (patch.contains("description")) description = util::compactWhitespace(patch["description"].asString(description));
    if (patch.contains("category")) category = util::toLower(patch["category"].asString(category));
    if (patch.contains("county")) county = util::compactWhitespace(patch["county"].asString(county));
    if (patch.contains("price")) price = patch["price"].asNumber(price);
    if (patch.contains("quantity")) quantity = static_cast<int>(patch["quantity"].asNumber(quantity));
    if (patch.contains("status") && auth.isAdmin()) status = parseListingStatus(patch["status"].asString(listingStatusName(status)));
    if (patch.contains("archived")) archived = patch["archived"].asBool(archived);
    result.merge(validate());
}

JsonValue Listing::toJson() const {
    JsonValue::object_type obj;
    obj["id"] = JsonValue(id);
    obj["sellerId"] = JsonValue(sellerId);
    obj["title"] = JsonValue(title);
    obj["description"] = JsonValue(description);
    obj["category"] = JsonValue(category);
    obj["county"] = JsonValue(county);
    obj["price"] = JsonValue(price);
    obj["quantity"] = JsonValue(static_cast<double>(quantity));
    obj["status"] = JsonValue(listingStatusName(status));
    obj["archived"] = JsonValue(archived);
    obj["views"] = JsonValue(static_cast<double>(views));
    JsonValue::array_type mediaArray;
    for (const auto& m : media) {
        JsonValue::object_type mo;
        mo["filename"] = JsonValue(m.filename);
        mo["mimeType"] = JsonValue(m.mimeType);
        mo["sizeBytes"] = JsonValue(static_cast<double>(m.sizeBytes));
        mo["path"] = JsonValue(m.path);
        mo["checksum"] = JsonValue(m.checksum);
        mediaArray.emplace_back(mo);
    }
    obj["media"] = JsonValue(mediaArray);
    return JsonValue(obj);
}

Listing listingFromJson(const JsonValue& value) {
    if (!value.isObject()) throw ParseError("listing must be a JSON object");
    Listing listing;
    listing.id = value["id"].asString(value["_id"].asString());
    listing.sellerId = value["sellerId"].asString(value["seller"].asString(value["ownerId"].asString()));
    listing.title = util::compactWhitespace(value["title"].asString(value["name"].asString()));
    listing.description = util::compactWhitespace(value["description"].asString(value["desc"].asString()));
    listing.category = util::toLower(value["category"].asString());
    listing.county = util::compactWhitespace(value["county"].asString(value["location"].asString()));
    listing.price = value["price"].asNumber(value["amount"].asNumber(0));
    listing.quantity = static_cast<int>(value["quantity"].asNumber(value["stock"].asNumber(1)));
    listing.status = parseListingStatus(value["status"].asString(value["state"].asString("pending")));
    listing.archived = value["archived"].asBool(false) || listing.status == ListingStatus::Archived;
    listing.views = static_cast<std::int64_t>(value["views"].asNumber(value["viewCount"].asNumber(0)));
    if (value["media"].isArray()) {
        for (const auto& item : value["media"].asArray()) {
            MediaMetadata meta;
            meta.filename = item["filename"].asString(item["name"].asString());
            meta.mimeType = item["mimeType"].asString(item["mime"].asString(item["type"].asString()));
            meta.sizeBytes = static_cast<std::int64_t>(item["sizeBytes"].asNumber(item["size"].asNumber(0)));
            meta.path = item["path"].asString(item["url"].asString());
            meta.checksum = item["checksum"].asString(item["sha256"].asString());
            listing.media.push_back(std::move(meta));
        }
    } else if (value["image"].isString() || value["imageUrl"].isString()) {
        MediaMetadata meta;
        meta.filename = value["image"].asString(value["imageUrl"].asString());
        meta.mimeType = "image/" + util::extensionOf(meta.filename);
        meta.path = meta.filename;
        listing.media.push_back(meta);
    }
    return listing;
}

Listing listingFromJsonText(std::string_view input) { return listingFromJson(parseJson(input)); }

std::vector<Listing> listingsFromJsonText(std::string_view input) {
    JsonValue root = parseJson(input);
    std::vector<Listing> listings;
    if (root.isArray()) {
        for (const auto& item : root.asArray()) listings.push_back(listingFromJson(item));
    } else if (root.isObject() && root["listings"].isArray()) {
        for (const auto& item : root["listings"].asArray()) listings.push_back(listingFromJson(item));
    } else if (root.isObject()) {
        listings.push_back(listingFromJson(root));
    } else {
        throw ParseError("listing JSON must be object or array");
    }
    return listings;
}

std::vector<Listing> filterVisibleListings(const std::vector<Listing>& listings) {
    std::vector<Listing> out;
    for (const auto& listing : listings) if (listing.isVisible()) out.push_back(listing);
    return out;
}

} // namespace sokomoja
