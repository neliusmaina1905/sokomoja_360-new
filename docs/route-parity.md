# Route parity notes

The C++ router models the JavaScript marketplace API as native command dispatch. Static routes are registered and scored ahead of dynamic routes so high-specificity routes do not fall through to generic handlers.

Important modeled routes include:

- `/api/admin/listings`
- `/api/admin/all`
- `/api/admin/listings/{listingId}`
- `/api/admin/delete`
- `/api/admin/sellers/delete`
- `/api/admin/deletions/{id}`
- `/api/admin/reports`
- `/api/admin/reports/{reportId}`
- `/api/admin/analytics`
- `/api/admin/analytics-advanced`
- `/api/admin/buyers`
- `/api/admin/buyers/{buyerId}`
- `/api/admin/sellers/{sellerId}`
- `/api/listings`
- `/api/listings/all`
- `/api/listings/create`
- `/api/listings/update`
- `/api/listings/delete`
- `/api/listings/upload`
- `/api/listings/seller-info`
- `/api/listings/{id}`
- `/api/listings/{id}/reviews`
- `/api/listings/{id}/report`
- `/api/seller/listings`
- `/api/seller/create-listing`
- `/api/seller/upload`
- `/api/seller/stats`
- `/api/verify-documents`
- `/api/auth/login`
- `/api/auth/register`
- `/api/auth/me`
- `/api/messages/send`
- `/api/messages/thread`
- `/api/reviews/create`
- `/api/reviews/by-seller`
- `/api/migrate-social`

The router tests assert that `/api/listings/seller-info` resolves as a static route before `/api/listings/{id}` and that nested admin/listing routes resolve to their intended handlers.
