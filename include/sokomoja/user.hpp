#pragma once
#include "sokomoja/json_store.hpp"
#include "sokomoja/errors.hpp"
#include <string>
#include <vector>

namespace sokomoja {

struct User {
    std::string id;
    std::string name;
    std::string email;
    std::string phone;
    std::string county;
    std::string role;
    bool active{true};

    ValidationResult validate() const;
    JsonValue toJson() const;
};

User userFromJson(const JsonValue& value);
std::vector<User> usersFromJsonText(std::string_view input);

} // namespace sokomoja
