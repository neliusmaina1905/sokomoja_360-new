#include "sokomoja/response.hpp"

namespace sokomoja {

Response Response::text(int status, std::string body, std::string routeName) {
    Response r;
    r.status = status;
    r.body = std::move(body);
    r.routeName = std::move(routeName);
    r.headers["content-type"] = "text/plain";
    return r;
}

Response Response::json(int status, std::string body, std::string routeName) {
    Response r;
    r.status = status;
    r.body = std::move(body);
    r.routeName = std::move(routeName);
    r.headers["content-type"] = "application/json";
    return r;
}

} // namespace sokomoja
