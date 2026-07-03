#include "test_common.hpp"
#include "sokomoja/review.hpp"
using namespace sokomoja;
int main() {
    auto ok = reviewFromJson(parseJson("{\"listingId\":\"l1\",\"sellerId\":\"s1\",\"buyerId\":\"b1\",\"rating\":5,\"comment\":\"Good seller\"}"));
    CHECK_TRUE(ok.validate().ok());
    auto bad = reviewFromJson(parseJson("{\"listingId\":\"l1\",\"buyerId\":\"b1\",\"rating\":8}"));
    CHECK_TRUE(!bad.validate().ok());
    return 0;
}
