#include "sokomoja/listing_lifecycle.hpp"
#include "sokomoja/marketplace_repository.hpp"
#include "sokomoja/message_review_workflow.hpp"
#include "sokomoja/migration_workflow.hpp"
#include "sokomoja/report_workflow.hpp"
#include "sokomoja/route_workflow.hpp"
#include "sokomoja/search_planner.hpp"
#include "sokomoja/upload_pipeline.hpp"
#include "sokomoja/verification_workflow.hpp"
#include <cstdint>
#include <string>

namespace {
sokomoja::MarketplaceRepository seedRepository() {
    sokomoja::MarketplaceRepository repo;
    sokomoja::SellerProfile seller;
    seller.user.id = "seller-a";
    seller.user.name = "Seller A";
    seller.user.email = "seller@example.test";
    seller.user.role = "seller";
    seller.shopName = "Fuzzer Farm";
    repo.sellers.push_back(seller);
    sokomoja::BuyerProfile buyer;
    buyer.user.id = "buyer-a";
    buyer.user.name = "Buyer A";
    buyer.user.email = "buyer@example.test";
    buyer.user.role = "buyer";
    repo.buyers.push_back(buyer);
    sokomoja::Listing listing;
    listing.id = "listing-a";
    listing.sellerId = "seller-a";
    listing.title = "Fresh maize";
    listing.description = "Seed listing for composite fuzzing";
    listing.category = "maize";
    listing.county = "Baringo";
    listing.price = 250;
    listing.quantity = 20;
    listing.status = sokomoja::ListingStatus::Active;
    repo.listings.push_back(listing);
    return repo;
}

std::string bounded(const uint8_t* data, size_t size, size_t max) {
    if (size > max) size = max;
    return std::string(reinterpret_cast<const char*>(data), size);
}
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    std::string input = bounded(data, size, 8192);
    sokomoja::MarketplaceRepository repo = seedRepository();
    try {
        sokomoja::UploadPipeline pipeline;
        auto upload = pipeline.processBatch(input, sokomoja::MediaKind::Unknown);
        (void)upload.toJson();
    } catch (...) {}
    try {
        sokomoja::SearchPlanner planner;
        auto plan = planner.build(input);
        auto results = planner.execute(repo.listings, plan);
        for (const auto& listing : results) (void)planner.scoreListing(listing, plan);
    } catch (...) {}
    try {
        sokomoja::VerificationWorkflow workflow;
        auto result = workflow.evaluate(input);
        (void)result.toJson();
    } catch (...) {}
    try {
        sokomoja::MigrationWorkflow workflow;
        auto summary = workflow.migrate(std::string_view(input));
        (void)summary.toJson();
    } catch (...) {}
    try {
        sokomoja::ReportWorkflow workflow;
        auto summary = workflow.ingestAndResolve(input, repo, sokomoja::AuthContext::admin("admin-a"));
        (void)summary.toJson();
    } catch (...) {}
    try {
        sokomoja::MessageReviewWorkflow workflow;
        (void)workflow.parseAndSummarize(input);
    } catch (...) {}
    try {
        sokomoja::RouteWorkflowEngine engine(repo);
        std::string path = input.find('/') == std::string::npos ? "/api/listings/" + input : input;
        sokomoja::Request request = sokomoja::Request::route(size % 2 ? "POST" : "GET", path, input);
        request.auth = size % 3 == 0 ? sokomoja::AuthContext::admin("admin-a") : (size % 3 == 1 ? sokomoja::AuthContext::seller("seller-a") : sokomoja::AuthContext::buyer("buyer-a"));
        (void)engine.handle(request);
    } catch (...) {}
    try {
        auto json = sokomoja::tryParseJson(input);
        if (json) {
            sokomoja::ListingLifecyclePolicy policy;
            for (auto& listing : repo.listings) {
                (void)policy.summarizePatch(listing, *json, sokomoja::AuthContext::seller("seller-a"));
                (void)policy.allowedNextStatuses(listing, sokomoja::AuthContext::admin("admin-a"));
            }
        }
    } catch (...) {}
    return 0;
}
