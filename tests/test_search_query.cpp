#include "test_common.hpp"
#include "sokomoja/search_query.hpp"
using namespace sokomoja;
int main() {
    auto q = parseSearchQuery("category=maize&county=Baringo&minPrice=100&maxPrice=5000&q=fresh");
    CHECK_TRUE(q.validate().ok());
    Listing l; l.id="l1"; l.sellerId="s1"; l.title="Fresh maize"; l.description="harvested today"; l.category="maize"; l.county="Baringo"; l.price=300; l.quantity=4; l.status=ListingStatus::Active;
    CHECK_TRUE(q.matches(l));
    auto bad = parseSearchQuery("minPrice=50&maxPrice=10");
    CHECK_TRUE(!bad.validate().ok());
    return 0;
}
