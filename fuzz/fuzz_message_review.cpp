#include "sokomoja/message_thread.hpp"
#include "sokomoja/review.hpp"
#include <cstdint>
#include <string>
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string input(reinterpret_cast<const char*>(data), size);
    try { auto threads = sokomoja::threadsFromJsonText(input); for (const auto& t : threads) (void)t.validate().summary(); } catch (...) {}
    try { auto reviews = sokomoja::reviewsFromJsonText(input); for (const auto& r : reviews) (void)r.validate().summary(); } catch (...) {}
    return 0;
}
