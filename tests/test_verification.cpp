#include "test_common.hpp"
#include "sokomoja/verification.hpp"
using namespace sokomoja;
int main() {
    auto missingBack = makeVerificationRequest("front.jpg", "", "national_id");
    CHECK_TRUE(!missingBack.validate().ok());
    auto permit = makeVerificationRequest("permit.pdf", "", "business_permit");
    permit.front.mimeType = "application/pdf";
    CHECK_TRUE(permit.validate().ok());
    auto parsed = parseVerificationMetadata("documentType=passport&front=front.png&frontMime=image/png&frontSize=1000");
    CHECK_EQ(parsed.documentType, "passport");
    return 0;
}
