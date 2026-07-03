#pragma once
#include "sokomoja/route_table.hpp"
#include <string>

namespace sokomoja {

class Router {
public:
    Router();
    Response dispatch(Request request) const;
    const RouteTable& table() const { return table_; }
private:
    RouteTable table_;
    void registerRoutes();
};

} // namespace sokomoja
