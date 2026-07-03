#include "sokomoja/router.hpp"
#include <cstdint>
#include <string>
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string input(reinterpret_cast<const char*>(data), size);
    std::string method = "GET";
    if (!input.empty()) method = (input[0] % 3 == 0) ? "POST" : (input[0] % 3 == 1) ? "DELETE" : "GET";
    std::string path = input.find('/') == std::string::npos ? "/api/listings/" + input : input;
    try { sokomoja::Router{}.dispatch(sokomoja::Request::route(method, path)); } catch (...) {}
    return 0;
}
