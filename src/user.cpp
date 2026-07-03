#include "sokomoja/user.hpp"
#include "sokomoja/util.hpp"

namespace sokomoja {

ValidationResult User::validate() const {
    ValidationResult r;
    if (id.empty()) r.warning("user.id.empty", "id", "legacy user record has no id");
    if (util::compactWhitespace(name).empty()) r.error("user.name.empty", "name", "name is required");
    if (email.find('@') == std::string::npos) r.warning("user.email.suspicious", "email", "email is missing @ and may be a phone-only legacy account");
    if (role.empty()) r.warning("user.role.empty", "role", "role is not set");
    return r;
}

JsonValue User::toJson() const {
    JsonValue::object_type obj;
    obj["id"] = JsonValue(id); obj["name"] = JsonValue(name); obj["email"] = JsonValue(email);
    obj["phone"] = JsonValue(phone); obj["county"] = JsonValue(county); obj["role"] = JsonValue(role); obj["active"] = JsonValue(active);
    return JsonValue(obj);
}

User userFromJson(const JsonValue& value) {
    User u;
    u.id = value["id"].asString(value["_id"].asString());
    u.name = util::compactWhitespace(value["name"].asString(value["fullName"].asString()));
    u.email = util::toLower(value["email"].asString());
    u.phone = value["phone"].asString(value["phoneNumber"].asString());
    u.county = util::compactWhitespace(value["county"].asString(value["location"].asString()));
    u.role = util::toLower(value["role"].asString(value["userType"].asString()));
    u.active = !value["deleted"].asBool(false) && value["active"].asBool(true);
    return u;
}

std::vector<User> usersFromJsonText(std::string_view input) {
    JsonValue root = parseJson(input);
    std::vector<User> out;
    const auto& arr = root.isArray() ? root.asArray() : root["users"].asArray();
    for (const auto& item : arr) out.push_back(userFromJson(item));
    if (out.empty() && root.isObject() && !root["users"].isArray()) out.push_back(userFromJson(root));
    return out;
}

} // namespace sokomoja
