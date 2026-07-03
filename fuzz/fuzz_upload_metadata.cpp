#include "sokomoja/upload_processor.hpp"
#include <cstdint>
#include <string>
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string input(reinterpret_cast<const char*>(data), size);
    try { auto d = sokomoja::UploadProcessor{}.process(input); (void)d.validation.summary(); } catch (...) {}
    return 0;
}
