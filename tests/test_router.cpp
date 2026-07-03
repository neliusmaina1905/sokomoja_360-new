#include "test_common.hpp"
#include "sokomoja/router.hpp"
using namespace sokomoja;
int main() {
    Router r;
    auto sellerInfo = r.dispatch(Request::route("GET", "/api/listings/seller-info"));
    CHECK_EQ(sellerInfo.status, 200);
    CHECK_EQ(sellerInfo.routeName, "listings.seller_info");
    auto detail = r.dispatch(Request::route("GET", "/api/listings/listing-123"));
    CHECK_EQ(detail.routeName, "listings.detail");
    CHECK_TRUE(detail.body.find("listing-123") != std::string::npos);
    auto missing = r.dispatch(Request::route("GET", "/api/listings/listing-123/unknown"));
    CHECK_EQ(missing.status, 404);
    return 0;
}
