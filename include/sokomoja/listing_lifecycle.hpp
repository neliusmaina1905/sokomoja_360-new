#pragma once
#include "sokomoja/auth_context.hpp"
#include "sokomoja/errors.hpp"
#include "sokomoja/listing.hpp"
#include "sokomoja/json_store.hpp"
#include <map>
#include <string>
#include <vector>

namespace sokomoja {

enum class ListingAction {
    Create,
    Edit,
    SubmitForReview,
    Approve,
    Reject,
    Archive,
    Restore,
    Delete,
    RecordView
};

struct LifecycleDecision {
    bool allowed{false};
    ListingStatus before{ListingStatus::Pending};
    ListingStatus after{ListingStatus::Pending};
    std::string reason;
    ValidationResult validation;
    JsonValue toJson() const;
};

struct ListingPatchSummary {
    std::vector<std::string> changedFields;
    std::vector<std::string> retainedFields;
    ValidationResult validation;
    JsonValue toJson() const;
};

class ListingLifecyclePolicy {
public:
    LifecycleDecision decide(const Listing& listing, ListingAction action, const AuthContext& actor) const;
    LifecycleDecision apply(Listing& listing, ListingAction action, const AuthContext& actor) const;
    ListingPatchSummary summarizePatch(const Listing& listing, const JsonValue& patch, const AuthContext& actor) const;
    ValidationResult validateCreateRequest(const Listing& listing, const AuthContext& actor) const;
    std::vector<ListingStatus> allowedNextStatuses(const Listing& listing, const AuthContext& actor) const;
    std::map<std::string, std::size_t> countByStatus(const std::vector<Listing>& listings) const;
    JsonValue statusMatrixFor(const AuthContext& actor) const;
};

std::string listingActionName(ListingAction action);
ListingAction parseListingAction(const std::string& action);
ListingStatus inferLegacyListingStatus(const JsonValue& value);

} // namespace sokomoja
