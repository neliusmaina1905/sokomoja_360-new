#include "test_common.hpp"
#include "sokomoja/report.hpp"
using namespace sokomoja;
int main() {
    auto r = reportFromJson(parseJson("{\"listing\":\"l1\",\"userId\":\"b1\",\"reason\":\"duplicate\",\"severity\":3}"));
    CHECK_TRUE(r.validate().ok());
    auto bad = reportFromJson(parseJson("{\"reason\":\"unknown\",\"severity\":9}"));
    CHECK_TRUE(!bad.validate().ok());
    return 0;
}
