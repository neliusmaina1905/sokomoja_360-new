#include "sokomoja/marketplace_repository.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>
#include <fstream>
#include <set>

namespace sokomoja {

JsonValue RepositoryMutationResult::toJson() const {
    JsonValue::object_type obj;
    obj["changed"] = JsonValue(changed);
    obj["id"] = JsonValue(id);
    obj["action"] = JsonValue(action);
    obj["validation"] = JsonValue(validation.summary());
    obj["object"] = object;
    return JsonValue(obj);
}

JsonValue OwnershipDecision::toJson() const {
    JsonValue::object_type obj;
    obj["allowed"] = JsonValue(allowed);
    obj["actorId"] = JsonValue(actorId);
    obj["sellerId"] = JsonValue(sellerId);
    obj["listingId"] = JsonValue(listingId);
    obj["reason"] = JsonValue(reason);
    return JsonValue(obj);
}

void MarketplaceRepository::clear() {
    users.clear();
    sellers.clear();
    buyers.clear();
    listings.clear();
    reports.clear();
    reviews.clear();
    threads.clear();
    auditLog = AuditLog{};
}

namespace {
JsonValue readFileJson(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) throw NotFoundError("seed file missing: " + path.string());
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return parseJson(text);
}

template <typename T, typename Fn>
void loadArrayLike(const JsonValue& root, const std::string& key, std::vector<T>& out, Fn fn) {
    if (root.isArray()) {
        for (const auto& item : root.asArray()) out.push_back(fn(item));
    } else if (root.isObject() && root[key].isArray()) {
        for (const auto& item : root[key].asArray()) out.push_back(fn(item));
    } else if (root.isObject()) {
        out.push_back(fn(root));
    }
}

std::string nextId(const std::string& prefix, std::size_t size) {
    return prefix + "-" + std::to_string(size + 1);
}
}

void MarketplaceRepository::loadFromJson(const JsonValue& root) {
    if (!root.isObject()) throw ParseError("repository root must be a JSON object");
    if (root["users"].isArray()) for (const auto& item : root["users"].asArray()) users.push_back(userFromJson(item));
    if (root["sellers"].isArray()) for (const auto& item : root["sellers"].asArray()) sellers.push_back(sellerFromJson(item));
    if (root["buyers"].isArray()) for (const auto& item : root["buyers"].asArray()) buyers.push_back(buyerFromJson(item));
    if (root["listings"].isArray()) for (const auto& item : root["listings"].asArray()) listings.push_back(listingFromJson(item));
    if (root["reports"].isArray()) for (const auto& item : root["reports"].asArray()) reports.push_back(reportFromJson(item));
    if (root["reviews"].isArray()) for (const auto& item : root["reviews"].asArray()) reviews.push_back(reviewFromJson(item));
    if (root["messages"].isArray()) for (const auto& item : root["messages"].asArray()) threads.push_back(threadFromJson(item));
    if (root["threads"].isArray()) for (const auto& item : root["threads"].asArray()) threads.push_back(threadFromJson(item));
}

void MarketplaceRepository::loadFromJsonText(std::string_view text) {
    clear();
    loadFromJson(parseJson(text));
}

void MarketplaceRepository::loadSeedDirectory(const std::filesystem::path& directory) {
    clear();
    auto loadIf = [&](const std::string& file, auto fn) {
        std::filesystem::path path = directory / file;
        if (!std::filesystem::exists(path)) return;
        JsonValue root = readFileJson(path);
        fn(root);
    };
    loadIf("seed_users.json", [&](const JsonValue& root) {
        if (root.isArray()) for (const auto& item : root.asArray()) users.push_back(userFromJson(item));
        if (root.isObject() && root["users"].isArray()) for (const auto& item : root["users"].asArray()) users.push_back(userFromJson(item));
        if (root.isObject() && root["sellers"].isArray()) for (const auto& item : root["sellers"].asArray()) sellers.push_back(sellerFromJson(item));
        if (root.isObject() && root["buyers"].isArray()) for (const auto& item : root["buyers"].asArray()) buyers.push_back(buyerFromJson(item));
    });
    loadIf("seed_listings.json", [&](const JsonValue& root) { loadArrayLike(root, "listings", listings, listingFromJson); });
    loadIf("seed_reports.json", [&](const JsonValue& root) { loadArrayLike(root, "reports", reports, reportFromJson); });
    loadIf("seed_reviews.json", [&](const JsonValue& root) { loadArrayLike(root, "reviews", reviews, reviewFromJson); });
    loadIf("seed_messages.json", [&](const JsonValue& root) { loadArrayLike(root, "threads", threads, threadFromJson); });
}

JsonValue MarketplaceRepository::toJson() const {
    JsonValue::array_type userArray;
    for (const auto& user : users) userArray.emplace_back(user.toJson());
    JsonValue::array_type sellerArray;
    for (const auto& seller : sellers) sellerArray.emplace_back(seller.toJson());
    JsonValue::array_type buyerArray;
    for (const auto& buyer : buyers) buyerArray.emplace_back(buyer.toJson());
    JsonValue::array_type listingArray;
    for (const auto& listing : listings) listingArray.emplace_back(listing.toJson());
    JsonValue::array_type reportArray;
    for (const auto& report : reports) reportArray.emplace_back(report.toJson());
    JsonValue::array_type reviewArray;
    for (const auto& review : reviews) reviewArray.emplace_back(review.toJson());
    JsonValue::array_type threadArray;
    for (const auto& thread : threads) threadArray.emplace_back(thread.toJson());
    JsonValue::object_type obj;
    obj["users"] = JsonValue(userArray);
    obj["sellers"] = JsonValue(sellerArray);
    obj["buyers"] = JsonValue(buyerArray);
    obj["listings"] = JsonValue(listingArray);
    obj["reports"] = JsonValue(reportArray);
    obj["reviews"] = JsonValue(reviewArray);
    obj["threads"] = JsonValue(threadArray);
    obj["audit"] = auditLog.toJson();
    return JsonValue(obj);
}

Listing* MarketplaceRepository::findListing(const std::string& id) {
    auto it = std::find_if(listings.begin(), listings.end(), [&](const Listing& l) { return l.id == id; });
    return it == listings.end() ? nullptr : &*it;
}
const Listing* MarketplaceRepository::findListing(const std::string& id) const {
    auto it = std::find_if(listings.begin(), listings.end(), [&](const Listing& l) { return l.id == id; });
    return it == listings.end() ? nullptr : &*it;
}
SellerProfile* MarketplaceRepository::findSeller(const std::string& id) {
    auto it = std::find_if(sellers.begin(), sellers.end(), [&](const SellerProfile& s) { return s.user.id == id; });
    return it == sellers.end() ? nullptr : &*it;
}
const SellerProfile* MarketplaceRepository::findSeller(const std::string& id) const {
    auto it = std::find_if(sellers.begin(), sellers.end(), [&](const SellerProfile& s) { return s.user.id == id; });
    return it == sellers.end() ? nullptr : &*it;
}
BuyerProfile* MarketplaceRepository::findBuyer(const std::string& id) {
    auto it = std::find_if(buyers.begin(), buyers.end(), [&](const BuyerProfile& b) { return b.user.id == id; });
    return it == buyers.end() ? nullptr : &*it;
}
const BuyerProfile* MarketplaceRepository::findBuyer(const std::string& id) const {
    auto it = std::find_if(buyers.begin(), buyers.end(), [&](const BuyerProfile& b) { return b.user.id == id; });
    return it == buyers.end() ? nullptr : &*it;
}
Report* MarketplaceRepository::findReport(const std::string& id) {
    auto it = std::find_if(reports.begin(), reports.end(), [&](const Report& r) { return r.id == id; });
    return it == reports.end() ? nullptr : &*it;
}
Review* MarketplaceRepository::findReview(const std::string& id) {
    auto it = std::find_if(reviews.begin(), reviews.end(), [&](const Review& r) { return r.id == id; });
    return it == reviews.end() ? nullptr : &*it;
}
MessageThread* MarketplaceRepository::findThread(const std::string& id) {
    auto it = std::find_if(threads.begin(), threads.end(), [&](const MessageThread& t) { return t.id == id; });
    return it == threads.end() ? nullptr : &*it;
}

OwnershipDecision MarketplaceRepository::checkListingOwnership(const std::string& listingId, const AuthContext& actor) const {
    OwnershipDecision d;
    d.actorId = actor.userId;
    d.listingId = listingId;
    const Listing* listing = findListing(listingId);
    if (!listing) {
        d.reason = "listing not found";
        return d;
    }
    d.sellerId = listing->sellerId;
    if (actor.isAdmin()) {
        d.allowed = true;
        d.reason = "admin may manage any listing";
    } else if (actor.isSeller() && actor.userId == listing->sellerId) {
        d.allowed = true;
        d.reason = "seller owns listing";
    } else {
        d.reason = "actor does not own listing";
    }
    return d;
}

RepositoryMutationResult MarketplaceRepository::createListing(Listing listing, const AuthContext& actor) {
    RepositoryMutationResult result;
    result.action = "create_listing";
    ListingLifecyclePolicy policy;
    if (listing.id.empty()) listing.id = nextId("listing", listings.size());
    if (listing.sellerId.empty() && actor.isSeller()) listing.sellerId = actor.userId;
    auto decision = policy.decide(listing, ListingAction::Create, actor);
    result.id = listing.id;
    result.validation.merge(decision.validation);
    if (!decision.allowed) return result;
    listing.status = decision.after;
    listings.push_back(listing);
    auditLog.record(actor, "listing.create", listing.id, listing.title);
    result.changed = true;
    result.object = listings.back().toJson();
    return result;
}

RepositoryMutationResult MarketplaceRepository::updateListing(const std::string& listingId, const JsonValue& patch, const AuthContext& actor) {
    RepositoryMutationResult result;
    result.action = "update_listing";
    result.id = listingId;
    Listing* listing = findListing(listingId);
    if (!listing) {
        result.validation.error("listing.update.not_found", "listingId", "listing not found");
        return result;
    }
    ListingLifecyclePolicy policy;
    auto patchSummary = policy.summarizePatch(*listing, patch, actor);
    result.validation.merge(patchSummary.validation);
    if (!result.validation.ok()) return result;
    listing->applyPatch(patch, actor, result.validation);
    auto transition = policy.apply(*listing, ListingAction::Edit, actor);
    result.validation.merge(transition.validation);
    if (!result.validation.ok()) return result;
    auditLog.record(actor, "listing.update", listingId, util::join(patchSummary.changedFields, ","));
    result.changed = true;
    result.object = listing->toJson();
    return result;
}

RepositoryMutationResult MarketplaceRepository::transitionListing(const std::string& listingId, ListingAction action, const AuthContext& actor) {
    RepositoryMutationResult result;
    result.action = listingActionName(action);
    result.id = listingId;
    Listing* listing = findListing(listingId);
    if (!listing) {
        result.validation.error("listing.transition.not_found", "listingId", "listing not found");
        return result;
    }
    ListingLifecyclePolicy policy;
    auto decision = policy.apply(*listing, action, actor);
    result.validation.merge(decision.validation);
    if (!decision.allowed || !result.validation.ok()) return result;
    auditLog.record(actor, "listing." + listingActionName(action), listingId, decision.reason);
    result.changed = true;
    result.object = listing->toJson();
    return result;
}

RepositoryMutationResult MarketplaceRepository::deleteListing(const std::string& listingId, const AuthContext& actor) {
    return transitionListing(listingId, ListingAction::Delete, actor);
}

RepositoryMutationResult MarketplaceRepository::recordListingView(const std::string& listingId, const AuthContext& actor) {
    return transitionListing(listingId, ListingAction::RecordView, actor);
}

RepositoryMutationResult MarketplaceRepository::submitReport(Report report, const AuthContext& actor) {
    RepositoryMutationResult result;
    result.action = "submit_report";
    if (report.id.empty()) report.id = nextId("report", reports.size());
    if (report.reporterId.empty()) report.reporterId = actor.userId;
    result.id = report.id;
    result.validation.merge(report.validate());
    if (!findListing(report.listingId)) result.validation.warning("report.listing.missing", "listingId", "report refers to a listing not present in current snapshot");
    if (!result.validation.ok()) return result;
    reports.push_back(report);
    auditLog.record(actor, "report.submit", report.id, report.reason);
    result.changed = true;
    result.object = reports.back().toJson();
    return result;
}

RepositoryMutationResult MarketplaceRepository::resolveReport(const std::string& reportId, ReportStatus status, const AuthContext& actor, const std::string& details) {
    RepositoryMutationResult result;
    result.action = "resolve_report";
    result.id = reportId;
    if (!actor.isAdmin()) {
        result.validation.error("report.resolve.role", "auth", "admin role is required to resolve reports");
        return result;
    }
    Report* report = findReport(reportId);
    if (!report) {
        result.validation.error("report.resolve.not_found", "reportId", "report not found");
        return result;
    }
    report->status = status;
    if (!details.empty()) report->details = util::compactWhitespace(report->details + " " + details);
    auditLog.record(actor, "report.resolve", reportId, reportStatusName(status));
    result.changed = true;
    result.object = report->toJson();
    return result;
}

RepositoryMutationResult MarketplaceRepository::createReview(Review review, const AuthContext& actor) {
    RepositoryMutationResult result;
    result.action = "create_review";
    if (review.id.empty()) review.id = nextId("review", reviews.size());
    if (review.buyerId.empty()) review.buyerId = actor.userId;
    result.id = review.id;
    result.validation.merge(review.validate());
    if (!actor.isBuyer() && !actor.isAdmin()) result.validation.warning("review.role.unusual", "auth", "review actor is not a buyer; retained for moderation");
    if (!result.validation.ok()) return result;
    reviews.push_back(review);
    auditLog.record(actor, "review.create", review.id, review.listingId);
    result.changed = true;
    result.object = reviews.back().toJson();
    return result;
}

RepositoryMutationResult MarketplaceRepository::sendMessage(Message message, const AuthContext& actor) {
    RepositoryMutationResult result;
    result.action = "send_message";
    if (message.id.empty()) message.id = nextId("message", threads.size());
    if (message.fromUserId.empty()) message.fromUserId = actor.userId;
    result.id = message.id;
    result.validation.merge(message.validate());
    if (!result.validation.ok()) return result;
    std::string buyerId = actor.isBuyer() ? actor.userId : message.toUserId;
    std::string sellerId = actor.isSeller() ? actor.userId : message.toUserId;
    auto it = std::find_if(threads.begin(), threads.end(), [&](const MessageThread& t) {
        return t.listingId == message.listingId && ((t.buyerId == buyerId && t.sellerId == sellerId) || (t.buyerId == message.toUserId && t.sellerId == message.fromUserId));
    });
    if (it == threads.end()) {
        MessageThread thread;
        thread.id = nextId("thread", threads.size());
        thread.buyerId = buyerId;
        thread.sellerId = sellerId;
        thread.listingId = message.listingId;
        thread.messages.push_back(message);
        threads.push_back(thread);
        result.object = threads.back().toJson();
    } else {
        it->messages.push_back(message);
        result.object = it->toJson();
    }
    auditLog.record(actor, "message.send", message.id, message.listingId);
    result.changed = true;
    return result;
}

std::vector<Listing> MarketplaceRepository::listingsForSeller(const std::string& sellerId) const {
    std::vector<Listing> out;
    for (const auto& listing : listings) if (listing.sellerId == sellerId) out.push_back(listing);
    return out;
}

std::vector<Listing> MarketplaceRepository::visibleListings() const {
    return filterVisibleListings(listings);
}

std::vector<Listing> MarketplaceRepository::searchListings(const SearchQuery& query) const {
    return applySearchQuery(listings, query);
}

AnalyticsSummary MarketplaceRepository::analytics() const {
    return aggregateMarketplace(listings, reports, reviews);
}

ValidationResult MarketplaceRepository::validateIntegrity() const {
    ValidationResult result;
    std::set<std::string> listingIds;
    std::set<std::string> sellerIds;
    for (const auto& seller : sellers) sellerIds.insert(seller.user.id);
    for (const auto& listing : listings) {
        result.merge(listing.validate());
        if (!listingIds.insert(listing.id).second) result.error("repository.listing.duplicate", "id", "duplicate listing id: " + listing.id);
        if (!listing.sellerId.empty() && !sellerIds.empty() && !sellerIds.count(listing.sellerId)) result.warning("repository.listing.seller_missing", "sellerId", "listing seller is not present in seller table: " + listing.sellerId);
    }
    for (const auto& report : reports) {
        result.merge(report.validate());
        if (!report.listingId.empty() && !listingIds.count(report.listingId)) result.warning("repository.report.listing_missing", "listingId", "report references missing listing: " + report.listingId);
    }
    for (const auto& review : reviews) result.merge(review.validate());
    for (const auto& thread : threads) result.merge(thread.validate());
    return result;
}

MarketplaceRepository repositoryFromSeedFiles(const std::filesystem::path& directory) {
    MarketplaceRepository repo;
    repo.loadSeedDirectory(directory);
    return repo;
}

} // namespace sokomoja
