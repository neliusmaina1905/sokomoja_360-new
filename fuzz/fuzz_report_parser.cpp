#include "sokomoja/report.hpp"
#include <cstdint>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string_view input(reinterpret_cast<const char*>(data), size);
    try {
        auto reports = sokomoja::reportsFromJsonText(input);
        for (const auto& r : reports) {
            (void)r.validate().summary();
        }
    } catch (...) {}
    return 0;
}
