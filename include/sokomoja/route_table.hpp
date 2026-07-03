#pragma once
#include "sokomoja/request.hpp"
#include "sokomoja/response.hpp"
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace sokomoja {

using RouteHandler = std::function<Response(const Request&)>;

struct RouteMatch {
    std::string name;
    std::map<std::string, std::string> params;
    int priority{0};
    RouteHandler handler;
};

struct RouteEntry {
    std::string method;
    std::string pattern;
    std::string name;
    RouteHandler handler;
    std::size_t order{0};
};

class RouteTable {
public:
    void add(std::string method, std::string pattern, std::string name, RouteHandler handler);
    std::optional<RouteMatch> resolve(const Request& request) const;
    std::vector<std::string> routeNames() const;
    const std::vector<RouteEntry>& entries() const { return entries_; }
private:
    std::vector<RouteEntry> entries_;
};

} // namespace sokomoja
