#include "sokomoja/auth_context.hpp"
#include "sokomoja/util.hpp"

namespace sokomoja {

bool AuthContext::isAuthenticated() const { return role != UserRole::Guest && !userId.empty(); }
bool AuthContext::isAdmin() const { return role == UserRole::Admin || permissions.count("admin") > 0; }
bool AuthContext::isSeller() const { return role == UserRole::Seller || isAdmin(); }
bool AuthContext::isBuyer() const { return role == UserRole::Buyer || isAdmin(); }
bool AuthContext::canManageSeller(const std::string& sellerId) const { return isAdmin() || (role == UserRole::Seller && userId == sellerId); }
AuthContext AuthContext::guest() { return {}; }
AuthContext AuthContext::admin(std::string id) { return {std::move(id), UserRole::Admin, {"admin", "audit:write"}}; }
AuthContext AuthContext::seller(std::string id) { return {std::move(id), UserRole::Seller, {"listing:write"}}; }
AuthContext AuthContext::buyer(std::string id) { return {std::move(id), UserRole::Buyer, {"review:write", "message:write"}}; }

std::string roleName(UserRole role) {
    switch (role) {
        case UserRole::Guest: return "guest";
        case UserRole::Buyer: return "buyer";
        case UserRole::Seller: return "seller";
        case UserRole::Admin: return "admin";
    }
    return "guest";
}

UserRole parseRole(const std::string& value) {
    std::string v = util::toLower(util::trim(value));
    if (v == "admin") return UserRole::Admin;
    if (v == "seller") return UserRole::Seller;
    if (v == "buyer") return UserRole::Buyer;
    return UserRole::Guest;
}

} // namespace sokomoja
