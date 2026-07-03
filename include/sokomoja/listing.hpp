#pragma once
#include "sokomoja/auth_context.hpp"
#include "sokomoja/errors.hpp"
#include "sokomoja/json_store.hpp"
#include "sokomoja/media_validator.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace sokomoja {

enum class ListingStatus { Draft, Pending, Active, Archived, Deleted, Rejected };

struct Listing {
    std::string id;
    std::string sellerId;
    std::string title;
    std::string description;
    std::string category;
    std::string county;
    double price{0.0};
    int quantity{1};
    ListingStatus status{ListingStatus::Pending};
    bool archived{false};
    std::int64_t views{0};
    std::vector<MediaMetadata> media;

    bool isVisible() const;
    bool canEdit(const AuthContext& auth) const;
    ValidationResult validate() const;
    void applyPatch(const JsonValue& patch, const AuthContext& auth, ValidationResult& result);
    JsonValue toJson() const;
};

std::string listingStatusName(ListingStatus status);
ListingStatus parseListingStatus(const std::string& status);
Listing listingFromJson(const JsonValue& value);
Listing listingFromJsonText(std::string_view input);
std::vector<Listing> listingsFromJsonText(std::string_view input);
std::vector<Listing> filterVisibleListings(const std::vector<Listing>& listings);

} // namespace sokomoja
