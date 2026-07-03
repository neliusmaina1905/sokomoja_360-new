#pragma once
#include "sokomoja/auth_context.hpp"
#include <map>
#include <string>

namespace sokomoja {

struct Request {
    std::string method{"GET"};
    std::string path{"/"};
    std::string query;
    std::string body;
    std::map<std::string, std::string> headers;
    std::map<std::string, std::string> params;
    AuthContext auth{AuthContext::guest()};

    static Request route(std::string method, std::string path, std::string body = {});
    std::string header(const std::string& name, std::string fallback = {}) const;
};

} // namespace sokomoja
