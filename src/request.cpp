#include "sokomoja/request.hpp"
#include "sokomoja/util.hpp"

namespace sokomoja {

Request Request::route(std::string method, std::string path, std::string body) {
    Request req;
    req.method = util::toLower(method);
    if (req.method == "get") req.method = "GET";
    else if (req.method == "post") req.method = "POST";
    else if (req.method == "put") req.method = "PUT";
    else if (req.method == "delete") req.method = "DELETE";
    else req.method = std::move(method);
    auto qpos = path.find('?');
    if (qpos != std::string::npos) {
        req.path = path.substr(0, qpos);
        req.query = path.substr(qpos + 1);
    } else {
        req.path = std::move(path);
    }
    req.body = std::move(body);
    return req;
}

std::string Request::header(const std::string& name, std::string fallback) const {
    auto it = headers.find(name);
    if (it != headers.end()) return it->second;
    std::string lower = util::toLower(name);
    for (const auto& [key, value] : headers) {
        if (util::toLower(key) == lower) return value;
    }
    return fallback;
}

} // namespace sokomoja
