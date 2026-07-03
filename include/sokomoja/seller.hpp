#pragma once
#include "sokomoja/user.hpp"
#include <map>
#include <string>

namespace sokomoja {

struct SellerProfile {
    User user;
    std::string shopName;
    std::string bio;
    bool verified{false};
    std::map<std::string, std::string> socialLinks;

    ValidationResult validate() const;
    JsonValue toJson() const;
};

SellerProfile sellerFromJson(const JsonValue& value);

} // namespace sokomoja
