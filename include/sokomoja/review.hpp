#pragma once
#include "sokomoja/errors.hpp"
#include "sokomoja/json_store.hpp"
#include <string>
#include <vector>

namespace sokomoja {

struct Review {
    std::string id;
    std::string listingId;
    std::string sellerId;
    std::string buyerId;
    int rating{0};
    std::string comment;
    bool hidden{false};

    ValidationResult validate() const;
    JsonValue toJson() const;
};

Review reviewFromJson(const JsonValue& value);
std::vector<Review> reviewsFromJsonText(std::string_view input);

} // namespace sokomoja
