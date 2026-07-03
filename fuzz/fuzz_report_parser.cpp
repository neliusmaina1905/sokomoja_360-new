#include "sokomoja/report.hpp"
#include <cstdint>
#include <string>
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string input(reinterpret_cast<const char*>(data), size);
    try { auto reports = sokomoja::reportsFromJsonText(input); for (const auto& r : reports) (void)r.validate().summary(); } catch (...) {}
    return 0;
}
