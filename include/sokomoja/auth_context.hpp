#pragma once
#include <string>
#include <set>

namespace sokomoja {

enum class UserRole { Guest, Buyer, Seller, Admin };

struct AuthContext {
    std::string userId;
    UserRole role{UserRole::Guest};
    std::set<std::string> permissions;

    bool isAuthenticated() const;
    bool isAdmin() const;
    bool isSeller() const;
    bool isBuyer() const;
    bool canManageSeller(const std::string& sellerId) const;
    static AuthContext guest();
    static AuthContext admin(std::string id = "admin");
    static AuthContext seller(std::string id);
    static AuthContext buyer(std::string id);
};

std::string roleName(UserRole role);
UserRole parseRole(const std::string& value);

} // namespace sokomoja
