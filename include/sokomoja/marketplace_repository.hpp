#pragma once
#include "sokomoja/analytics.hpp"
#include "sokomoja/audit_log.hpp"
#include "sokomoja/buyer.hpp"
#include "sokomoja/listing_lifecycle.hpp"
#include "sokomoja/message_thread.hpp"
#include "sokomoja/report.hpp"
#include "sokomoja/review.hpp"
#include "sokomoja/seller.hpp"
#include "sokomoja/search_query.hpp"
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace sokomoja {

struct RepositoryMutationResult {
    bool changed{false};
    std::string id;
    std::string action;
    ValidationResult validation;
    JsonValue object;
    JsonValue toJson() const;
};

struct OwnershipDecision {
    bool allowed{false};
    std::string actorId;
    std::string sellerId;
    std::string listingId;
    std::string reason;
    JsonValue toJson() const;
};

class MarketplaceRepository {
public:
    std::vector<User> users;
    std::vector<SellerProfile> sellers;
    std::vector<BuyerProfile> buyers;
    std::vector<Listing> listings;
    std::vector<Report> reports;
    std::vector<Review> reviews;
    std::vector<MessageThread> threads;
    AuditLog auditLog;

    void clear();
    void loadFromJson(const JsonValue& root);
    void loadFromJsonText(std::string_view text);
    void loadSeedDirectory(const std::filesystem::path& directory);
    JsonValue toJson() const;

    Listing* findListing(const std::string& id);
    const Listing* findListing(const std::string& id) const;
    SellerProfile* findSeller(const std::string& id);
    const SellerProfile* findSeller(const std::string& id) const;
    BuyerProfile* findBuyer(const std::string& id);
    const BuyerProfile* findBuyer(const std::string& id) const;
    Report* findReport(const std::string& id);
    Review* findReview(const std::string& id);
    MessageThread* findThread(const std::string& id);

    OwnershipDecision checkListingOwnership(const std::string& listingId, const AuthContext& actor) const;
    RepositoryMutationResult createListing(Listing listing, const AuthContext& actor);
    RepositoryMutationResult updateListing(const std::string& listingId, const JsonValue& patch, const AuthContext& actor);
    RepositoryMutationResult transitionListing(const std::string& listingId, ListingAction action, const AuthContext& actor);
    RepositoryMutationResult deleteListing(const std::string& listingId, const AuthContext& actor);
    RepositoryMutationResult recordListingView(const std::string& listingId, const AuthContext& actor);

    RepositoryMutationResult submitReport(Report report, const AuthContext& actor);
    RepositoryMutationResult resolveReport(const std::string& reportId, ReportStatus status, const AuthContext& actor, const std::string& details = {});
    RepositoryMutationResult createReview(Review review, const AuthContext& actor);
    RepositoryMutationResult sendMessage(Message message, const AuthContext& actor);

    std::vector<Listing> listingsForSeller(const std::string& sellerId) const;
    std::vector<Listing> visibleListings() const;
    std::vector<Listing> searchListings(const SearchQuery& query) const;
    AnalyticsSummary analytics() const;
    ValidationResult validateIntegrity() const;
};

MarketplaceRepository repositoryFromSeedFiles(const std::filesystem::path& directory);

} // namespace sokomoja
