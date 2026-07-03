#include "sokomoja/search_query.hpp"
#include <cstdint>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string_view input(reinterpret_cast<const char*>(data), size);
    try {
        auto q = sokomoja::parseSearchQuery(input);
        (void)q.validate().summary();
    } catch (...) {}
    return 0;
}
