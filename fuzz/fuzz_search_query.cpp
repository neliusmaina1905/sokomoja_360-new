#include "sokomoja/search_query.hpp"
#include <cstdint>
#include <string>
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string input(reinterpret_cast<const char*>(data), size);
    try { auto q = sokomoja::parseSearchQuery(input); (void)q.validate().summary(); } catch (...) {}
    return 0;
}
