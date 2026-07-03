#pragma once
#include "sokomoja/audit_log.hpp"
#include "sokomoja/router.hpp"
#include <filesystem>
#include <string>

namespace sokomoja {

class Application {
public:
    explicit Application(std::filesystem::path dataRoot = "data");
    Response route(std::string method, std::string path, std::string body = {}) const;
    std::string runCommand(const std::vector<std::string>& args) const;
private:
    std::filesystem::path dataRoot_;
    Router router_;
};

} // namespace sokomoja
