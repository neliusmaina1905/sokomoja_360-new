#pragma once
#include "sokomoja/user.hpp"
#include <string>
#include <vector>

namespace sokomoja {

struct BuyerProfile {
    User user;
    std::vector<std::string> savedListings;
    std::vector<std::string> inquiryIds;

    ValidationResult validate() const;
    JsonValue toJson() const;
};

BuyerProfile buyerFromJson(const JsonValue& value);

} // namespace sokomoja
