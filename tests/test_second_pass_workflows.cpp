#include "test_common.hpp"
#include "sokomoja/data_quality.hpp"
#include "sokomoja/listing_lifecycle.hpp"
#include "sokomoja/marketplace_repository.hpp"
#include "sokomoja/message_review_workflow.hpp"
#include "sokomoja/migration_workflow.hpp"
#include "sokomoja/report_workflow.hpp"
#include "sokomoja/route_workflow.hpp"
#include "sokomoja/search_planner.hpp"
#include "sokomoja/upload_pipeline.hpp"
#include "sokomoja/verification_workflow.hpp"

using namespace sokomoja;

static Listing makeListing(std::string id, std::string seller, std::string category, std::string county, double price) {
    Listing listing;
    listing.id = std::move(id);
    listing.sellerId = std::move(seller);
    listing.title = "Fresh " + category + " harvest";
    listing.description = "Clean produce from a verified farm with flexible delivery";
    listing.category = std::move(category);
    listing.county = std::move(county);
    listing.price = price;
    listing.quantity = 20;
    listing.status = ListingStatus::Active;
    listing.views = 7;
    MediaMetadata media;
    media.filename = "photo.jpg";
    media.mimeType = "image/jpeg";
    media.sizeBytes = 2048;
    media.path = "uploads/photo.jpg";
    listing.media.push_back(media);
    return listing;
}

static MarketplaceRepository makeRepository() {
    MarketplaceRepository repo;
    SellerProfile seller;
    seller.user.id = "seller-a";
    seller.user.name = "Seller A";
    seller.user.email = "seller@example.test";
    seller.user.role = "seller";
    seller.shopName = "Baringo Farm";
    seller.verified = true;
    seller.socialLinks["facebook"] = "baringo-farm";
    repo.sellers.push_back(seller);
    BuyerProfile buyer;
    buyer.user.id = "buyer-a";
    buyer.user.name = "Buyer A";
    buyer.user.email = "buyer@example.test";
    buyer.user.role = "buyer";
    buyer.savedListings.push_back("listing-a");
    repo.buyers.push_back(buyer);
    repo.listings.push_back(makeListing("listing-a", "seller-a", "maize", "Baringo", 350));
    repo.listings.push_back(makeListing("listing-b", "seller-a", "beans", "Nakuru", 900));
    Report report;
    report.id = "report-a";
    report.listingId = "listing-a";
    report.sellerId = "seller-a";
    report.reporterId = "buyer-a";
    report.reason = "fraud";
    report.severity = 5;
    repo.reports.push_back(report);
    Review review;
    review.id = "review-a";
    review.listingId = "listing-a";
    review.sellerId = "seller-a";
    review.buyerId = "buyer-a";
    review.rating = 4;
    review.comment = "Good seller and clean produce";
    repo.reviews.push_back(review);
    MessageThread thread;
    thread.id = "thread-a";
    thread.buyerId = "buyer-a";
    thread.sellerId = "seller-a";
    thread.listingId = "listing-a";
    Message m;
    m.id = "message-a";
    m.fromUserId = "buyer-a";
    m.toUserId = "seller-a";
    m.listingId = "listing-a";
    m.body = "Is this maize still available?";
    thread.messages.push_back(m);
    repo.threads.push_back(thread);
    return repo;
}

static int test_repository_listing_lifecycle() {
    MarketplaceRepository repo = makeRepository();
    auto owner = AuthContext::seller("seller-a");
    auto stranger = AuthContext::seller("seller-b");
    CHECK_TRUE(repo.checkListingOwnership("listing-a", owner).allowed);
    CHECK_TRUE(!repo.checkListingOwnership("listing-a", stranger).allowed);
    JsonValue::object_type patch;
    patch["price"] = JsonValue(360.0);
    patch["title"] = JsonValue("Updated maize harvest");
    auto denied = repo.updateListing("listing-a", JsonValue(patch), stranger);
    CHECK_TRUE(!denied.changed);
    CHECK_TRUE(denied.validation.errorCount() > 0);
    auto updated = repo.updateListing("listing-a", JsonValue(patch), owner);
    CHECK_TRUE(updated.changed);
    CHECK_TRUE(repo.findListing("listing-a") != nullptr);
    CHECK_EQ(repo.findListing("listing-a")->price, 360.0);
    CHECK_EQ(listingStatusName(repo.findListing("listing-a")->status), std::string("pending"));
    auto approved = repo.transitionListing("listing-a", ListingAction::Approve, AuthContext::admin("admin-a"));
    CHECK_TRUE(approved.changed);
    CHECK_EQ(listingStatusName(repo.findListing("listing-a")->status), std::string("active"));
    auto archived = repo.transitionListing("listing-a", ListingAction::Archive, owner);
    CHECK_TRUE(archived.changed);
    CHECK_TRUE(repo.findListing("listing-a")->archived);
    auto deletedBySeller = repo.deleteListing("listing-a", owner);
    CHECK_TRUE(deletedBySeller.changed);
    CHECK_EQ(listingStatusName(repo.findListing("listing-a")->status), std::string("deleted"));
    return 0;
}

static int test_create_listing_validation_paths() {
    MarketplaceRepository repo = makeRepository();
    Listing listing;
    listing.title = "Okra";
    listing.description = "Fresh okra from irrigated farm";
    listing.category = "vegetables";
    listing.county = "Baringo";
    listing.price = 120;
    listing.quantity = 15;
    auto created = repo.createListing(listing, AuthContext::seller("seller-a"));
    CHECK_TRUE(created.changed);
    CHECK_EQ(repo.listings.size(), static_cast<std::size_t>(3));
    CHECK_EQ(repo.listings.back().sellerId, std::string("seller-a"));
    CHECK_EQ(listingStatusName(repo.listings.back().status), std::string("pending"));
    Listing wrongSeller = listing;
    wrongSeller.sellerId = "seller-b";
    auto denied = repo.createListing(wrongSeller, AuthContext::seller("seller-a"));
    CHECK_TRUE(!denied.changed);
    CHECK_TRUE(denied.validation.errorCount() > 0);
    Listing bad = listing;
    bad.price = -1;
    auto badResult = repo.createListing(bad, AuthContext::seller("seller-a"));
    CHECK_TRUE(!badResult.changed);
    CHECK_TRUE(badResult.validation.errorCount() > 0);
    return 0;
}

static int test_upload_pipeline_multi_stage() {
    UploadPipeline pipeline;
    auto image = pipeline.processOne("filename=photo.jpg&mimeType=image/jpeg&sizeBytes=524288&path=public/uploads/photo.jpg&checksum=abcdef0123456789", MediaKind::Image);
    CHECK_EQ(uploadRiskName(image.risk), std::string("low"));
    CHECK_EQ(mediaKindName(image.extensionKind), std::string("image"));
    CHECK_EQ(mediaKindName(image.mimeKind), std::string("image"));
    CHECK_TRUE(image.decision.validation.ok());
    auto conflict = pipeline.processOne("filename=movie.jpg&mimeType=video/mp4&sizeBytes=2048&path=../tmp/movie.jpg", MediaKind::Image);
    CHECK_TRUE(conflict.risk == UploadRisk::High || conflict.risk == UploadRisk::Quarantine);
    CHECK_TRUE(!conflict.notes.empty());
    std::string batchText;
    batchText += "filename=front.pdf&mimeType=application/pdf&sizeBytes=1024&checksum=aaaaaaaaaaaaaaaa\n";
    batchText += "filename=bad.exe&mimeType=application/octet-stream&sizeBytes=1&checksum=bbbbbbbbbbbbbbbb\n";
    auto batch = pipeline.processBatch(batchText, MediaKind::Document);
    CHECK_EQ(batch.uploads.size(), static_cast<std::size_t>(2));
    CHECK_TRUE(batch.byRisk["quarantine"] >= 1 || batch.byRisk["high"] >= 1);
    CHECK_TRUE(batch.validation.errorCount() > 0);
    JsonValue json = batch.toJson();
    CHECK_TRUE(json["uploads"].isArray());
    return 0;
}

static int test_search_planner_repeated_and_sorting() {
    MarketplaceRepository repo = makeRepository();
    SearchPlanner planner;
    auto plan = planner.build("category=maize&category=maize&county=Baringo&minPrice=100&maxPrice=5000&sort=price&direction=desc&text=fresh");
    CHECK_TRUE(!plan.constraints.empty());
    bool sawRepeated = false;
    for (const auto& c : plan.constraints) if (c.field == "category" && c.repeated) sawRepeated = true;
    CHECK_TRUE(sawRepeated);
    auto matches = planner.execute(repo.listings, plan);
    CHECK_EQ(matches.size(), static_cast<std::size_t>(1));
    CHECK_EQ(matches.front().id, std::string("listing-a"));
    auto explanations = planner.explainMismatch(repo.listings.back(), plan);
    CHECK_TRUE(!explanations.empty());
    auto badPlan = planner.build("minPrice=9000&maxPrice=10&minQuantity=abc");
    CHECK_TRUE(!badPlan.warnings.empty());
    return 0;
}

static int test_verification_policy_combinations() {
    VerificationWorkflow workflow;
    std::string national = R"({"sellerId":"seller-a","documentType":"national_id","front":{"filename":"national-front.jpg","mimeType":"image/jpeg","sizeBytes":2000},"back":{"filename":"national-back.jpg","mimeType":"image/jpeg","sizeBytes":2000},"taxPin":"A123456789"})";
    auto ok = workflow.evaluate(national);
    CHECK_TRUE(ok.validation.ok());
    CHECK_EQ(ok.policy.documentType, std::string("national_id"));
    std::string missingBack = R"({"sellerId":"seller-a","documentType":"national_id","front":{"filename":"front.jpg","mimeType":"image/jpeg","sizeBytes":2000},"back":{"filename":"","mimeType":"","sizeBytes":0}})";
    auto bad = workflow.evaluate(missingBack);
    CHECK_TRUE(!bad.validation.ok());
    std::string passport = R"({"sellerId":"seller-a","documentType":"passport","front":{"filename":"passport.pdf","mimeType":"application/pdf","sizeBytes":2000},"back":{"filename":"","mimeType":"","sizeBytes":0}})";
    auto pass = workflow.evaluate(passport);
    CHECK_TRUE(pass.validation.ok());
    CHECK_TRUE(!pass.policy.requiresBack);
    return 0;
}

static int test_report_workflow_resolution_and_risk() {
    MarketplaceRepository repo = makeRepository();
    ReportWorkflow workflow;
    auto ranked = workflow.rankSellers(repo.reports);
    CHECK_TRUE(!ranked.empty());
    CHECK_EQ(ranked.front().sellerId, std::string("seller-a"));
    auto resolved = workflow.resolveByPolicy(repo, "report-a", AuthContext::admin("admin-a"));
    CHECK_TRUE(resolved.changed);
    CHECK_EQ(reportStatusName(repo.findReport("report-a")->status), std::string("resolved"));
    std::string reportJson = R"([{"id":"report-b","listingId":"listing-b","sellerId":"seller-a","reporterId":"buyer-a","reason":"duplicate","severity":1},{"id":"report-c","listingId":"missing","sellerId":"seller-a","reporterId":"buyer-a","reason":"fraud","severity":5}])";
    auto summary = workflow.ingestAndResolve(reportJson, repo, AuthContext::admin("admin-a"));
    CHECK_TRUE(summary.mutations.size() >= 2);
    CHECK_TRUE(!summary.sellerScores.empty());
    CHECK_TRUE(summary.analytics.totalReports >= 3);
    return 0;
}

static int test_migration_workflow_inconsistent_socials() {
    MigrationWorkflow workflow;
    std::string input = R"({"users":[{"id":"u1","name":"Jane","email":"jane@example.test","role":"seller","facebook":"jane.shop","fb":"https://facebook.com/duplicate","instagram":"@jane_farm","whatsapp":"+254700000000"},{"id":"u2","name":"Phone Only","phone":"0700000001","role":"seller","twitter":"old_handle"}]})";
    auto summary = workflow.migrate(std::string_view(input));
    CHECK_EQ(summary.migrated.size(), static_cast<std::size_t>(2));
    CHECK_TRUE(summary.findings.size() >= 4);
    CHECK_TRUE(summary.platformCounts.size() >= 3);
    CHECK_TRUE(summary.validation.ok() || summary.validation.hasWarnings());
    auto url = workflow.normalizeSocialUrl("instagram", "@baringo_farm");
    CHECK_EQ(url, std::string("https://instagram.com/baringo_farm"));
    return 0;
}

static int test_message_review_workflow() {
    MarketplaceRepository repo = makeRepository();
    MessageReviewWorkflow workflow;
    auto health = workflow.analyzeThread(repo.threads.front());
    CHECK_TRUE(health.hasBuyerMessage);
    CHECK_TRUE(!health.hasSellerMessage);
    CHECK_TRUE(!health.warnings.empty());
    Review suspicious;
    suspicious.id = "review-x";
    suspicious.listingId = "listing-a";
    suspicious.sellerId = "seller-a";
    suspicious.buyerId = "buyer-a";
    suspicious.rating = 1;
    suspicious.comment = "scam";
    auto decision = workflow.moderateReview(suspicious);
    CHECK_TRUE(decision.needsModeration);
    CHECK_TRUE(!decision.publishable);
    std::string combined = R"({"threads":[{"id":"t2","buyerId":"buyer-a","sellerId":"seller-a","listingId":"listing-a","messages":[{"id":"m2","fromUserId":"seller-a","toUserId":"buyer-a","listingId":"listing-a","body":"Yes"}]}],"reviews":[{"id":"r2","listingId":"listing-a","sellerId":"seller-a","buyerId":"buyer-a","rating":5,"comment":"Great"}]})";
    auto json = workflow.parseAndSummarize(combined);
    CHECK_TRUE(json.isObject());
    CHECK_TRUE(json["threads"].isArray());
    CHECK_TRUE(json["reviews"].isArray());
    return 0;
}

static int test_data_quality_and_integrity() {
    MarketplaceRepository repo = makeRepository();
    repo.listings.push_back(repo.listings.front());
    repo.reviews.front().listingId = "missing-listing";
    DataQualityAuditor auditor;
    auto report = auditor.audit(repo);
    CHECK_TRUE(!report.findings.empty());
    bool duplicate = false;
    bool missing = false;
    for (const auto& f : report.findings) {
        if (f.code == "listing.duplicate_id") duplicate = true;
        if (f.code == "review.listing_missing") missing = true;
    }
    CHECK_TRUE(duplicate);
    CHECK_TRUE(missing);
    auto integrity = repo.validateIntegrity();
    CHECK_TRUE(integrity.errorCount() > 0 || integrity.hasWarnings());
    return 0;
}

static int test_route_workflow_engine_real_paths() {
    MarketplaceRepository repo = makeRepository();
    RouteWorkflowEngine engine(repo);
    Request all = Request::route("GET", "/api/listings/all?category=maize&county=Baringo");
    all.auth = AuthContext::guest();
    auto listResponse = engine.handle(all);
    CHECK_TRUE(listResponse.ok());
    CHECK_EQ(listResponse.routeName, std::string("listings.all"));
    Request admin = Request::route("GET", "/api/admin/analytics");
    admin.auth = AuthContext::admin("admin-a");
    auto adminResponse = engine.handle(admin);
    CHECK_TRUE(adminResponse.ok());
    CHECK_EQ(adminResponse.routeName, std::string("admin.analytics"));
    Request create = Request::route("POST", "/api/listings/create", R"({"sellerId":"seller-a","title":"New goats","description":"Healthy young goats","category":"goats","county":"Baringo","price":4500,"quantity":4})");
    create.auth = AuthContext::seller("seller-a");
    auto createResponse = engine.handle(create);
    CHECK_TRUE(createResponse.ok());
    CHECK_EQ(createResponse.routeName, std::string("listings.create"));
    Request upload = Request::route("POST", "/api/listings/upload", "filename=photo.jpg&mimeType=image/jpeg&sizeBytes=1024");
    upload.auth = AuthContext::seller("seller-a");
    auto uploadResponse = engine.handle(upload);
    CHECK_TRUE(uploadResponse.status < 500);
    CHECK_EQ(uploadResponse.routeName, std::string("listings.upload"));
    return 0;
}

int main() {
    if (int rc = test_repository_listing_lifecycle()) return rc;
    if (int rc = test_create_listing_validation_paths()) return rc;
    if (int rc = test_upload_pipeline_multi_stage()) return rc;
    if (int rc = test_search_planner_repeated_and_sorting()) return rc;
    if (int rc = test_verification_policy_combinations()) return rc;
    if (int rc = test_report_workflow_resolution_and_risk()) return rc;
    if (int rc = test_migration_workflow_inconsistent_socials()) return rc;
    if (int rc = test_message_review_workflow()) return rc;
    if (int rc = test_data_quality_and_integrity()) return rc;
    if (int rc = test_route_workflow_engine_real_paths()) return rc;
    return 0;
}
