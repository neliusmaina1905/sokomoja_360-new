#include "sokomoja/migration.hpp"
#include <cstdint>
#include <string>
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string input(reinterpret_cast<const char*>(data), size);
    try { auto records = sokomoja::migrateUsersSocialRecords(input); for (const auto& r : records) (void)r.toJson(); } catch (...) {}
    return 0;
}
