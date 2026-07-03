#include "test_common.hpp"
#include "sokomoja/migration.hpp"
using namespace sokomoja;
int main() {
    auto records = migrateUsersSocialRecords("[{\"id\":\"s1\",\"name\":\"Seller\",\"role\":\"seller\",\"twitter\":\"@seller\",\"socialLinks\":{\"facebook\":\"fb.com/seller\"}}]");
    CHECK_EQ(records.size(), 1u);
    CHECK_TRUE(records[0].normalizedSocials.count("x") == 1);
    CHECK_TRUE(records[0].normalizedSocials.count("facebook") == 1);
    return 0;
}
