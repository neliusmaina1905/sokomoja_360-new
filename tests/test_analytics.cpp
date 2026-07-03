#include "test_common.hpp"
#include "sokomoja/analytics.hpp"
using namespace sokomoja;
int main() {
    auto reports = reportsFromJsonText("[{\"listingId\":\"l1\",\"sellerId\":\"s1\",\"reason\":\"fraud\",\"status\":\"open\"},{\"listingId\":\"l2\",\"sellerId\":\"s1\",\"reason\":\"spam\",\"status\":\"resolved\"}]");
    auto s = aggregateReports(reports);
    CHECK_EQ(s.totalReports, 2u);
    CHECK_EQ(s.unresolvedReports, 1u);
    CHECK_EQ(s.reportsBySeller["s1"], 2);
    return 0;
}
