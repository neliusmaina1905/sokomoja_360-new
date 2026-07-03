#include "sokomoja/listing_lifecycle.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>
#include <set>

namespace sokomoja {

std::string listingActionName(ListingAction action) {
    switch (action) {
        case ListingAction::Create: return "create";
        case ListingAction::Edit: return "edit";
        case ListingAction::SubmitForReview: return "submit_for_review";
        case ListingAction::Approve: return "approve";
        case ListingAction::Reject: return "reject";
        case ListingAction::Archive: return "archive";
        case ListingAction::Restore: return "restore";
        case ListingAction::Delete: return "delete";
        case ListingAction::RecordView: return "record_view";
    }
    return "unknown";
}

ListingAction parseListingAction(const std::string& action) {
    std::string a = util::toLower(util::trim(action));
    if (a == "create" || a == "new") return ListingAction::Create;
    if (a == "edit" || a == "update" || a == "patch") return ListingAction::Edit;
    if (a == "submit" || a == "submit_for_review" || a == "pending") return ListingAction::SubmitForReview;
    if (a == "approve" || a == "activate" || a == "publish") return ListingAction::Approve;
    if (a == "reject" || a == "deny") return ListingAction::Reject;
    if (a == "archive" || a == "hide") return ListingAction::Archive;
    if (a == "restore" || a == "unarchive") return ListingAction::Restore;
    if (a == "delete" || a == "remove") return ListingAction::Delete;
    return ListingAction::RecordView;
}

JsonValue LifecycleDecision::toJson() const {
    JsonValue::object_type obj;
    obj["allowed"] = JsonValue(allowed);
    obj["before"] = JsonValue(listingStatusName(before));
    obj["after"] = JsonValue(listingStatusName(after));
    obj["reason"] = JsonValue(reason);
    obj["errors"] = JsonValue(static_cast<double>(validation.errorCount()));
    obj["summary"] = JsonValue(validation.summary());
    return JsonValue(obj);
}

JsonValue ListingPatchSummary::toJson() const {
    JsonValue::array_type changed;
    for (const auto& field : changedFields) changed.emplace_back(field);
    JsonValue::array_type retained;
    for (const auto& field : retainedFields) retained.emplace_back(field);
    JsonValue::object_type obj;
    obj["changedFields"] = JsonValue(changed);
    obj["retainedFields"] = JsonValue(retained);
    obj["errors"] = JsonValue(static_cast<double>(validation.errorCount()));
    obj["summary"] = JsonValue(validation.summary());
    return JsonValue(obj);
}

namespace {
bool isTerminal(ListingStatus status) {
    return status == ListingStatus::Deleted || status == ListingStatus::Rejected;
}

bool sameSellerOrAdmin(const Listing& listing, const AuthContext& actor) {
    return actor.isAdmin() || (actor.isSeller() && actor.userId == listing.sellerId);
}

LifecycleDecision deny(const Listing& listing, ListingAction action, std::string reason) {
    LifecycleDecision d;
    d.allowed = false;
    d.before = listing.status;
    d.after = listing.status;
    d.reason = std::move(reason);
    d.validation.error("listing.lifecycle.denied", listingActionName(action), d.reason);
    return d;
}

LifecycleDecision allow(const Listing& listing, ListingAction action, ListingStatus after, std::string reason) {
    LifecycleDecision d;
    d.allowed = true;
    d.before = listing.status;
    d.after = after;
    d.reason = std::move(reason);
    if (action == ListingAction::RecordView) d.validation.info("listing.view.recorded", "views", "view may be counted after route authorization");
    return d;
}
}

LifecycleDecision ListingLifecyclePolicy::decide(const Listing& listing, ListingAction action, const AuthContext& actor) const {
    if (action != ListingAction::RecordView && action != ListingAction::Create && !actor.isAuthenticated()) {
        return deny(listing, action, "anonymous users cannot mutate listings");
    }
    if (action == ListingAction::RecordView) {
        if (listing.status == ListingStatus::Deleted) return deny(listing, action, "deleted listings cannot receive public views");
        return allow(listing, action, listing.status, "public or authenticated viewer may record a view");
    }
    if (action == ListingAction::Create) {
        if (!actor.isSeller() && !actor.isAdmin()) return deny(listing, action, "only sellers or admins can create listings");
        LifecycleDecision d = allow(listing, action, ListingStatus::Pending, "new listings enter review unless an admin approves later");
        d.validation.merge(validateCreateRequest(listing, actor));
        d.allowed = d.validation.ok();
        return d;
    }
    if (!sameSellerOrAdmin(listing, actor)) {
        return deny(listing, action, "seller ownership check failed");
    }
    if (listing.status == ListingStatus::Deleted && action != ListingAction::Restore) {
        return deny(listing, action, "deleted listing cannot be changed except by restore policy");
    }
    switch (action) {
        case ListingAction::Edit: {
            if (isTerminal(listing.status) && !actor.isAdmin()) return deny(listing, action, "seller cannot edit terminal listing state");
            ListingStatus next = actor.isAdmin() ? listing.status : ListingStatus::Pending;
            return allow(listing, action, next, actor.isAdmin() ? "admin edit keeps current state" : "seller edit returns listing to review");
        }
        case ListingAction::SubmitForReview:
            if (listing.status == ListingStatus::Active && !listing.archived) return deny(listing, action, "active listing is already published");
            return allow(listing, action, ListingStatus::Pending, "listing queued for admin review");
        case ListingAction::Approve:
            if (!actor.isAdmin()) return deny(listing, action, "only admins can approve listings");
            return allow(listing, action, ListingStatus::Active, "admin approved listing");
        case ListingAction::Reject:
            if (!actor.isAdmin()) return deny(listing, action, "only admins can reject listings");
            return allow(listing, action, ListingStatus::Rejected, "admin rejected listing");
        case ListingAction::Archive:
            if (listing.status == ListingStatus::Deleted) return deny(listing, action, "deleted listing cannot be archived");
            return allow(listing, action, ListingStatus::Archived, "listing hidden but retained for seller history");
        case ListingAction::Restore:
            if (!actor.isAdmin() && listing.status == ListingStatus::Deleted) return deny(listing, action, "only admin can restore deleted listing");
            return allow(listing, action, ListingStatus::Pending, "restored listing returns to review");
        case ListingAction::Delete:
            if (!actor.isAdmin() && listing.status == ListingStatus::Active) return deny(listing, action, "seller must archive active listing before delete review");
            return allow(listing, action, ListingStatus::Deleted, "listing marked deleted and removed from public routes");
        default:
            return allow(listing, action, listing.status, "no state transition requested");
    }
}

LifecycleDecision ListingLifecyclePolicy::apply(Listing& listing, ListingAction action, const AuthContext& actor) const {
    LifecycleDecision decision = decide(listing, action, actor);
    if (!decision.allowed) return decision;
    if (action == ListingAction::RecordView) {
        if (listing.views < 0) listing.views = 0;
        ++listing.views;
    } else {
        listing.status = decision.after;
        listing.archived = decision.after == ListingStatus::Archived;
        if (decision.after == ListingStatus::Active) listing.archived = false;
        if (decision.after == ListingStatus::Deleted) listing.archived = true;
    }
    decision.validation.merge(listing.validate());
    return decision;
}

ListingPatchSummary ListingLifecyclePolicy::summarizePatch(const Listing& listing, const JsonValue& patch, const AuthContext& actor) const {
    ListingPatchSummary summary;
    if (!patch.isObject()) {
        summary.validation.error("listing.patch.not_object", "body", "patch body must be object");
        return summary;
    }
    std::set<std::string> known{"title", "description", "category", "county", "price", "quantity", "status", "archived", "media"};
    for (const auto& [key, value] : patch.asObject()) {
        (void)value;
        if (known.count(key)) summary.changedFields.push_back(key);
        else summary.retainedFields.push_back(key);
    }
    if (!listing.canEdit(actor)) summary.validation.error("listing.patch.ownership", "sellerId", "actor cannot patch this listing");
    if (patch.contains("price") && patch["price"].asNumber(listing.price) < 0) summary.validation.error("listing.patch.price", "price", "price cannot be negative");
    if (patch.contains("quantity") && patch["quantity"].asNumber(listing.quantity) < 0) summary.validation.error("listing.patch.quantity", "quantity", "quantity cannot be negative");
    if (patch.contains("status") && !actor.isAdmin()) summary.validation.warning("listing.patch.status_ignored", "status", "seller supplied status is reviewed but not trusted");
    if (summary.changedFields.empty()) summary.validation.warning("listing.patch.empty", "body", "patch did not contain recognized listing fields");
    std::sort(summary.changedFields.begin(), summary.changedFields.end());
    std::sort(summary.retainedFields.begin(), summary.retainedFields.end());
    return summary;
}

ValidationResult ListingLifecyclePolicy::validateCreateRequest(const Listing& listing, const AuthContext& actor) const {
    ValidationResult result = listing.validate();
    if (!actor.isSeller() && !actor.isAdmin()) result.error("listing.create.role", "auth", "seller or admin role is required");
    if (actor.isSeller() && !listing.sellerId.empty() && listing.sellerId != actor.userId) {
        result.error("listing.create.seller_mismatch", "sellerId", "seller cannot create a listing for another seller");
    }
    if (listing.status == ListingStatus::Active && !actor.isAdmin()) {
        result.warning("listing.create.active_requested", "status", "seller requested active state; review process will downgrade to pending");
    }
    if (listing.media.empty()) result.warning("listing.create.no_media", "media", "listing has no uploaded media");
    return result;
}

std::vector<ListingStatus> ListingLifecyclePolicy::allowedNextStatuses(const Listing& listing, const AuthContext& actor) const {
    std::vector<ListingStatus> statuses;
    for (ListingAction action : {ListingAction::Edit, ListingAction::SubmitForReview, ListingAction::Approve, ListingAction::Reject, ListingAction::Archive, ListingAction::Restore, ListingAction::Delete}) {
        auto d = decide(listing, action, actor);
        if (d.allowed && std::find(statuses.begin(), statuses.end(), d.after) == statuses.end()) statuses.push_back(d.after);
    }
    return statuses;
}

std::map<std::string, std::size_t> ListingLifecyclePolicy::countByStatus(const std::vector<Listing>& listings) const {
    std::map<std::string, std::size_t> counts;
    for (const auto& listing : listings) counts[listingStatusName(listing.status)]++;
    return counts;
}

JsonValue ListingLifecyclePolicy::statusMatrixFor(const AuthContext& actor) const {
    JsonValue::object_type matrix;
    for (ListingStatus status : {ListingStatus::Draft, ListingStatus::Pending, ListingStatus::Active, ListingStatus::Archived, ListingStatus::Deleted, ListingStatus::Rejected}) {
        Listing sample;
        sample.id = "sample";
        sample.sellerId = actor.isSeller() ? actor.userId : "seller-a";
        sample.title = "Sample listing";
        sample.description = "Matrix validation listing";
        sample.category = "maize";
        sample.county = "Baringo";
        sample.price = 10;
        sample.status = status;
        JsonValue::array_type allowed;
        for (auto next : allowedNextStatuses(sample, actor)) allowed.emplace_back(listingStatusName(next));
        matrix[listingStatusName(status)] = JsonValue(allowed);
    }
    return JsonValue(matrix);
}

ListingStatus inferLegacyListingStatus(const JsonValue& value) {
    if (!value.isObject()) return ListingStatus::Pending;
    std::string explicitStatus = value["status"].asString(value["state"].asString());
    if (!explicitStatus.empty()) return parseListingStatus(explicitStatus);
    if (value["deleted"].asBool(false) || value["isDeleted"].asBool(false)) return ListingStatus::Deleted;
    if (value["archived"].asBool(false) || value["isArchived"].asBool(false)) return ListingStatus::Archived;
    if (value["approved"].asBool(false) || value["published"].asBool(false)) return ListingStatus::Active;
    if (value["rejected"].asBool(false)) return ListingStatus::Rejected;
    if (value["draft"].asBool(false)) return ListingStatus::Draft;
    return ListingStatus::Pending;
}

} // namespace sokomoja
