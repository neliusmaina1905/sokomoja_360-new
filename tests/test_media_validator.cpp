#include "test_common.hpp"
#include "sokomoja/media_validator.hpp"
using namespace sokomoja;
int main() {
    MediaValidator v;
    MediaMetadata m{"goat.png", "image/png", 1000, "", "", {}};
    CHECK_TRUE(v.validate(m, MediaKind::Image).ok());
    MediaMetadata tooLarge{"goat.png", "image/png", 99 * 1024 * 1024, "", "", {}};
    CHECK_TRUE(!v.validate(tooLarge, MediaKind::Image).ok());
    MediaMetadata wrong{"goat.exe", "application/octet-stream", 100, "", "", {}};
    CHECK_TRUE(!v.validate(wrong).ok());
    return 0;
}
