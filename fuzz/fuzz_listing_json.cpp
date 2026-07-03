#include "sokomoja/listing.hpp"
#include <cstdint>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string_view input(reinterpret_cast<const char*>(data), size);
    try {
        auto listings = sokomoja::listingsFromJsonText(input);
        for (const auto& l : listings) {
            (void)l.validate().summary();
        }
    } catch (...) {}
    return 0;
}
