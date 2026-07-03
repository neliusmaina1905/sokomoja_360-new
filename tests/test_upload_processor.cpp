#include "test_common.hpp"
#include "sokomoja/upload_processor.hpp"
using namespace sokomoja;
int main() {
    UploadProcessor p;
    auto ok = p.process("photo.jpg|image/jpeg|2048|public/uploads/photo.jpg", MediaKind::Image);
    CHECK_TRUE(ok.validation.ok());
    CHECK_EQ(mediaKindName(ok.kind), "image");
    auto bad = p.process("video.mp4|image/jpeg|999999999|../video.mp4", MediaKind::Video);
    CHECK_TRUE(!bad.validation.ok());
    CHECK_TRUE(bad.validation.issues.size() >= 2);
    auto json = p.process("{\"filename\":\"doc.pdf\",\"mimeType\":\"application/pdf\",\"size\":4096}", MediaKind::Document);
    CHECK_TRUE(json.validation.ok());
    return 0;
}
