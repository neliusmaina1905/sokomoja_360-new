#include "test_common.hpp"
#include "sokomoja/router.hpp"
using namespace sokomoja;
int main() {
    Router r;
    CHECK_EQ(r.dispatch(Request::route("GET", "/api/listings/all")).routeName, "listings.all");
    CHECK_EQ(r.dispatch(Request::route("GET", "/api/listings/42/reviews")).routeName, "listings.reviews");
    CHECK_EQ(r.dispatch(Request::route("POST", "/api/listings/42/report")).routeName, "listings.report");
    CHECK_EQ(r.dispatch(Request::route("POST", "/api/seller/create-listing")).routeName, "seller.create_listing");
    return 0;
}
