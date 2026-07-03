#include "sokomoja/upload_processor.hpp"
#include <cstdint>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string_view input(reinterpret_cast<const char*>(data), size);
    try {
        auto d = sokomoja::UploadProcessor{}.process(input);
        (void)d.validation.summary();
    } catch (...) {}
    return 0;
}
