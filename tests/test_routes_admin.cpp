#include "test_common.hpp"
#include "sokomoja/router.hpp"
using namespace sokomoja;
int main() {
    Router r;
    CHECK_EQ(r.dispatch(Request::route("GET", "/api/admin/listings")).routeName, "admin.listings.index");
    CHECK_EQ(r.dispatch(Request::route("GET", "/api/admin/listings/abc")).routeName, "admin.listings.detail");
    CHECK_EQ(r.dispatch(Request::route("GET", "/api/admin/analytics-advanced")).routeName, "admin.analytics.advanced");
    CHECK_EQ(r.dispatch(Request::route("DELETE", "/api/admin/sellers/delete")).routeName, "admin.sellers.delete");
    CHECK_EQ(r.dispatch(Request::route("GET", "/api/admin/buyers/buyer-1")).routeName, "admin.buyers.detail");
    return 0;
}
