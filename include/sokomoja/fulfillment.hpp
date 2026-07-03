#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace sokomoja {

enum class DeliveryMode {
    Pickup,
    Rider,
    Courier,
    CooperativeTruck,
    SellerDropoff,
    BuyerArranged
};

enum class FulfillmentStatus {
    Draft,
    Quoted,
    Reserved,
    Packed,
    Dispatched,
    Delivered,
    Failed,
    Cancelled,
    Returned
};

enum class DeliveryRisk {
    Low,
    Medium,
    High,
    Blocked
};

enum class AttemptOutcome {
    Pending,
    Successful,
    FailedNoContact,
    FailedBadAddress,
    FailedWeather,
    FailedCapacity,
    ReturnedToSeller
};

struct FulfillmentAddress {
    std::string county;
    std::string town;
    std::string landmark;
    std::string phone;
    std::string notes;
    bool ruralRoute{false};
    bool requiresColdChain{false};
    int distanceKm{0};
};

struct PackageLine {
    std::string listingId;
    std::string name;
    std::string category;
    int quantity{0};
    int weightGrams{0};
    bool fragile{false};
    bool perishable{false};
    bool livestock{false};
};

struct FulfillmentRequest {
    std::string orderId;
    std::string sellerId;
    std::string buyerId;
    FulfillmentAddress origin;
    FulfillmentAddress destination;
    std::vector<PackageLine> lines;
    DeliveryMode preferredMode{DeliveryMode::Rider};
    bool paid{false};
    bool buyerConfirmedPhone{false};
    bool sellerCanDropoff{false};
    int promisedHours{48};
};

struct CarrierQuote {
    std::string carrierId;
    DeliveryMode mode{DeliveryMode::Rider};
    std::int64_t priceCents{0};
    int etaHours{0};
    int capacityGrams{0};
    bool coldChain{false};
    bool livestockAllowed{false};
    std::vector<std::string> warnings;
};

struct DeliveryAttempt {
    std::string attemptId;
    std::string carrierId;
    AttemptOutcome outcome{AttemptOutcome::Pending};
    std::string note;
    int hourOffset{0};
};

struct FulfillmentIssue {
    std::string code;
    std::string message;
    bool blocking{false};
};

struct FulfillmentPlan {
    std::string planId;
    FulfillmentStatus status{FulfillmentStatus::Draft};
    DeliveryRisk risk{DeliveryRisk::Low};
    CarrierQuote selectedQuote;
    std::vector<CarrierQuote> quotes;
    std::vector<FulfillmentIssue> issues;
    std::vector<DeliveryAttempt> attempts;
    int totalWeightGrams{0};
    int itemCount{0};
    bool manualReview{false};
};

struct ServiceWindow {
    std::string county;
    DeliveryMode mode{DeliveryMode::Rider};
    int minHours{0};
    int maxHours{0};
    int maxDistanceKm{0};
    int maxWeightGrams{0};
    bool ruralAllowed{true};
    bool coldChain{false};
    bool livestockAllowed{false};
};

class FulfillmentPlanner {
public:
    FulfillmentPlanner();

    void addServiceWindow(ServiceWindow window);
    std::vector<FulfillmentIssue> validateRequest(const FulfillmentRequest& request) const;
    std::vector<CarrierQuote> quote(const FulfillmentRequest& request) const;
    FulfillmentPlan buildPlan(const FulfillmentRequest& request) const;
    FulfillmentStatus nextStatus(FulfillmentStatus current, AttemptOutcome outcome) const;
    DeliveryRisk classifyRisk(const FulfillmentRequest& request, const std::vector<FulfillmentIssue>& issues) const;

private:
    std::vector<ServiceWindow> windows_;

    CarrierQuote quoteForWindow(const FulfillmentRequest& request, const ServiceWindow& window, int index) const;
    bool windowMatches(const FulfillmentRequest& request, const ServiceWindow& window) const;
};

class DispatchBoard {
public:
    void addPlan(FulfillmentPlan plan);
    void recordAttempt(std::string_view planId, DeliveryAttempt attempt);
    void cancel(std::string_view planId, std::string reason);
    std::vector<FulfillmentPlan> byStatus(FulfillmentStatus status) const;
    std::vector<FulfillmentPlan> requiringManualReview() const;
    std::map<std::string, int> countByCarrier() const;
    std::optional<FulfillmentPlan> find(std::string_view planId) const;

private:
    std::vector<FulfillmentPlan> plans_;
};

std::string deliveryModeName(DeliveryMode mode);
std::string fulfillmentStatusName(FulfillmentStatus status);
std::string deliveryRiskName(DeliveryRisk risk);
std::string attemptOutcomeName(AttemptOutcome outcome);
int packageWeight(const std::vector<PackageLine>& lines);
int packageItemCount(const std::vector<PackageLine>& lines);
bool containsPerishable(const std::vector<PackageLine>& lines);
bool containsLivestock(const std::vector<PackageLine>& lines);
bool containsFragile(const std::vector<PackageLine>& lines);
std::int64_t estimateBaseDeliveryCents(const FulfillmentRequest& request, DeliveryMode mode);
std::string fulfillmentPlanToText(const FulfillmentPlan& plan);
std::map<std::string, int> summarizeIssues(const std::vector<FulfillmentPlan>& plans);
std::vector<FulfillmentPlan> filterHighRiskFulfillments(const std::vector<FulfillmentPlan>& plans);

} // namespace sokomoja

