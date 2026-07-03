#pragma once
#include <map>
#include <string>

namespace sokomoja {

struct Response {
    int status{200};
    std::string body;
    std::string routeName;
    std::map<std::string, std::string> headers;

    bool ok() const { return status >= 200 && status < 300; }
    static Response text(int status, std::string body, std::string routeName = {});
    static Response json(int status, std::string body, std::string routeName = {});
};

} // namespace sokomoja
