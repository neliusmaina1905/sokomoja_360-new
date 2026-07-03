#include "sokomoja/fulfillment.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace sokomoja {
namespace {

std::string normalizeCounty(std::string_view value) {
    std::string out;
    out.reserve(value.size());
    for (char c : value) {
        if (c >= 'A' && c <= 'Z') {
            out.push_back(static_cast<char>(c - 'A' + 'a'));
        } else {
            out.push_back(c);
        }
    }
    return out;
}

bool sameCounty(std::string_view a, std::string_view b) {
    return normalizeCounty(a) == normalizeCounty(b);
}

void addIssue(std::vector<FulfillmentIssue>& issues, std::string code, std::string message, bool blocking) {
    FulfillmentIssue issue;
    issue.code = std::move(code);
    issue.message = std::move(message);
    issue.blocking = blocking;
    issues.push_back(std::move(issue));
}

bool hasBlocking(const std::vector<FulfillmentIssue>& issues) {
    for (const auto& issue : issues) {
        if (issue.blocking) {
            return true;
        }
    }
    return false;
}

int modePriority(DeliveryMode mode) {
    switch (mode) {
        case DeliveryMode::Pickup: return 1;
        case DeliveryMode::BuyerArranged: return 2;
        case DeliveryMode::SellerDropoff: return 3;
        case DeliveryMode::Rider: return 4;
        case DeliveryMode::Courier: return 5;
        case DeliveryMode::CooperativeTruck: return 6;
    }
    return 10;
}

} // namespace

FulfillmentPlanner::FulfillmentPlanner() {
    addServiceWindow(ServiceWindow{"Nairobi", DeliveryMode::Rider, 4, 24, 40, 25000, true, false, false});
    addServiceWindow(ServiceWindow{"Nairobi", DeliveryMode::Courier, 8, 36, 80, 80000, true, true, false});
    addServiceWindow(ServiceWindow{"Baringo", DeliveryMode::CooperativeTruck, 12, 72, 220, 250000, true, false, true});
    addServiceWindow(ServiceWindow{"Mombasa", DeliveryMode::Courier, 8, 48, 100, 100000, true, true, false});
    addServiceWindow(ServiceWindow{"*", DeliveryMode::Pickup, 0, 12, 0, 1000000, true, false, true});
    addServiceWindow(ServiceWindow{"*", DeliveryMode::BuyerArranged, 0, 72, 0, 1000000, true, false, true});
}

void FulfillmentPlanner::addServiceWindow(ServiceWindow window) {
    if (window.maxHours < window.minHours) {
        std::swap(window.maxHours, window.minHours);
    }
    if (window.maxWeightGrams < 0) {
        window.maxWeightGrams = 0;
    }
    windows_.push_back(std::move(window));
}

std::vector<FulfillmentIssue> FulfillmentPlanner::validateRequest(const FulfillmentRequest& request) const {
    std::vector<FulfillmentIssue> issues;

    if (request.orderId.empty()) {
        addIssue(issues, "missing_order", "order id is required", true);
    }
    if (request.sellerId.empty()) {
        addIssue(issues, "missing_seller", "seller id is required", true);
    }
    if (request.buyerId.empty()) {
        addIssue(issues, "missing_buyer", "buyer id is required", true);
    }
    if (request.origin.county.empty()) {
        addIssue(issues, "missing_origin_county", "origin county is required", true);
    }
    if (request.destination.county.empty()) {
        addIssue(issues, "missing_destination_county", "destination county is required", true);
    }
    if (request.destination.phone.empty() || !request.buyerConfirmedPhone) {
        addIssue(issues, "phone_unconfirmed", "buyer phone must be confirmed before dispatch", true);
    }
    if (!request.paid && request.preferredMode != DeliveryMode::Pickup && request.preferredMode != DeliveryMode::BuyerArranged) {
        addIssue(issues, "unpaid_delivery", "paid order required for managed delivery", true);
    }
    if (request.lines.empty()) {
        addIssue(issues, "empty_package", "at least one package line is required", true);
    }

    for (const auto& line : request.lines) {
        if (line.listingId.empty()) {
            addIssue(issues, "line_missing_listing", "package line missing listing id", true);
        }
        if (line.quantity <= 0) {
            addIssue(issues, "line_invalid_quantity", "package line quantity must be positive", true);
        }
        if (line.weightGrams < 0) {
            addIssue(issues, "line_invalid_weight", "package line weight cannot be negative", true);
        }
    }

    int weight = packageWeight(request.lines);
    if (weight > 250000) {
        addIssue(issues, "very_heavy_package", "package exceeds cooperative truck planning threshold", false);
    }
    if (containsPerishable(request.lines) && request.destination.requiresColdChain) {
        addIssue(issues, "cold_chain_required", "perishable package requires cold-chain capable carrier", false);
    }
    if (containsLivestock(request.lines) && request.preferredMode == DeliveryMode::Rider) {
        addIssue(issues, "livestock_rider_mismatch", "livestock cannot be fulfilled by rider", true);
    }
    if (request.destination.ruralRoute && request.destination.landmark.empty()) {
        addIssue(issues, "rural_landmark_missing", "rural route requires a landmark", false);
    }
    if (request.promisedHours > 0 && request.promisedHours < 4) {
        addIssue(issues, "promise_too_short", "delivery promise is shorter than supported service windows", false);
    }

    return issues;
}

std::vector<CarrierQuote> FulfillmentPlanner::quote(const FulfillmentRequest& request) const {
    std::vector<CarrierQuote> quotes;
    int index = 0;
    for (const auto& window : windows_) {
        if (windowMatches(request, window)) {
            quotes.push_back(quoteForWindow(request, window, index));
            ++index;
        }
    }

    std::sort(quotes.begin(), quotes.end(), [](const CarrierQuote& a, const CarrierQuote& b) {
        if (a.etaHours != b.etaHours) {
            return a.etaHours < b.etaHours;
        }
        if (a.priceCents != b.priceCents) {
            return a.priceCents < b.priceCents;
        }
        return modePriority(a.mode) < modePriority(b.mode);
    });

    return quotes;
}

FulfillmentPlan FulfillmentPlanner::buildPlan(const FulfillmentRequest& request) const {
    FulfillmentPlan plan;
    plan.planId = "fulfillment-" + (request.orderId.empty() ? std::string("missing") : request.orderId);
    plan.totalWeightGrams = packageWeight(request.lines);
    plan.itemCount = packageItemCount(request.lines);
    plan.issues = validateRequest(request);
    plan.risk = classifyRisk(request, plan.issues);
    plan.quotes = quote(request);

    if (!plan.quotes.empty()) {
        plan.selectedQuote = plan.quotes.front();
        plan.status = hasBlocking(plan.issues) ? FulfillmentStatus::Draft : FulfillmentStatus::Quoted;
    } else {
        addIssue(plan.issues, "no_carrier_quote", "no carrier can satisfy this request", true);
        plan.status = FulfillmentStatus::Draft;
    }

    if (plan.risk == DeliveryRisk::High || plan.risk == DeliveryRisk::Blocked) {
        plan.manualReview = true;
    }

    return plan;
}

FulfillmentStatus FulfillmentPlanner::nextStatus(FulfillmentStatus current, AttemptOutcome outcome) const {
    if (current == FulfillmentStatus::Cancelled || current == FulfillmentStatus::Delivered || current == FulfillmentStatus::Returned) {
        return current;
    }

    switch (outcome) {
        case AttemptOutcome::Pending:
            if (current == FulfillmentStatus::Quoted) {
                return FulfillmentStatus::Reserved;
            }
            if (current == FulfillmentStatus::Reserved) {
                return FulfillmentStatus::Packed;
            }
            if (current == FulfillmentStatus::Packed) {
                return FulfillmentStatus::Dispatched;
            }
            return current;
        case AttemptOutcome::Successful:
            return FulfillmentStatus::Delivered;
        case AttemptOutcome::ReturnedToSeller:
            return FulfillmentStatus::Returned;
        case AttemptOutcome::FailedNoContact:
        case AttemptOutcome::FailedBadAddress:
        case AttemptOutcome::FailedWeather:
        case AttemptOutcome::FailedCapacity:
            return FulfillmentStatus::Failed;
    }
    return current;
}

DeliveryRisk FulfillmentPlanner::classifyRisk(const FulfillmentRequest& request, const std::vector<FulfillmentIssue>& issues) const {
    if (hasBlocking(issues)) {
        return DeliveryRisk::Blocked;
    }

    int score = 0;
    if (request.destination.ruralRoute) {
        score += 20;
    }
    if (request.destination.distanceKm > 120) {
        score += 20;
    }
    if (containsPerishable(request.lines)) {
        score += 20;
    }
    if (containsLivestock(request.lines)) {
        score += 25;
    }
    if (packageWeight(request.lines) > 100000) {
        score += 15;
    }
    if (!sameCounty(request.origin.county, request.destination.county)) {
        score += 10;
    }
    for (const auto& issue : issues) {
        if (!issue.blocking) {
            score += 5;
        }
    }

    if (score >= 70) {
        return DeliveryRisk::High;
    }
    if (score >= 35) {
        return DeliveryRisk::Medium;
    }
    return DeliveryRisk::Low;
}

CarrierQuote FulfillmentPlanner::quoteForWindow(const FulfillmentRequest& request, const ServiceWindow& window, int index) const {
    CarrierQuote quote;
    quote.carrierId = "carrier-" + deliveryModeName(window.mode) + "-" + std::to_string(index + 1);
    quote.mode = window.mode;
    quote.capacityGrams = window.maxWeightGrams;
    quote.coldChain = window.coldChain;
    quote.livestockAllowed = window.livestockAllowed;
    quote.etaHours = window.minHours;

    if (request.destination.distanceKm > 0 && window.maxDistanceKm > 0) {
        int distanceRatio = request.destination.distanceKm * 100 / std::max(1, window.maxDistanceKm);
        quote.etaHours += distanceRatio / 10;
    }
    if (request.destination.ruralRoute) {
        quote.etaHours += 8;
        quote.warnings.push_back("rural delivery route");
    }
    if (containsPerishable(request.lines) && !window.coldChain) {
        quote.warnings.push_back("no cold chain");
    }
    if (containsLivestock(request.lines) && !window.livestockAllowed) {
        quote.warnings.push_back("livestock not allowed");
    }

    quote.priceCents = estimateBaseDeliveryCents(request, window.mode);
    if (request.destination.ruralRoute) {
        quote.priceCents += 25000;
    }
    if (window.coldChain) {
        quote.priceCents += 15000;
    }
    if (window.mode == request.preferredMode) {
        quote.priceCents -= quote.priceCents / 20;
    }
    if (quote.priceCents < 0) {
        quote.priceCents = 0;
    }

    return quote;
}

bool FulfillmentPlanner::windowMatches(const FulfillmentRequest& request, const ServiceWindow& window) const {
    if (!(window.county == "*" || sameCounty(window.county, request.destination.county))) {
        return false;
    }
    if (request.destination.ruralRoute && !window.ruralAllowed) {
        return false;
    }
    if (window.maxDistanceKm > 0 && request.destination.distanceKm > window.maxDistanceKm) {
        return false;
    }
    if (packageWeight(request.lines) > window.maxWeightGrams) {
        return false;
    }
    if (request.destination.requiresColdChain && !window.coldChain) {
        return false;
    }
    if (containsLivestock(request.lines) && !window.livestockAllowed) {
        return false;
    }
    if (request.preferredMode == DeliveryMode::SellerDropoff && !request.sellerCanDropoff) {
        return false;
    }
    return true;
}

void DispatchBoard::addPlan(FulfillmentPlan plan) {
    auto existing = std::find_if(plans_.begin(), plans_.end(), [&](const FulfillmentPlan& item) {
        return item.planId == plan.planId;
    });
    if (existing == plans_.end()) {
        plans_.push_back(std::move(plan));
    } else {
        *existing = std::move(plan);
    }
}

void DispatchBoard::recordAttempt(std::string_view planId, DeliveryAttempt attempt) {
    for (auto& plan : plans_) {
        if (plan.planId == planId) {
            if (attempt.attemptId.empty()) {
                attempt.attemptId = plan.planId + "-attempt-" + std::to_string(plan.attempts.size() + 1);
            }
            FulfillmentPlanner planner;
            plan.status = planner.nextStatus(plan.status, attempt.outcome);
            plan.attempts.push_back(std::move(attempt));
            return;
        }
    }
}

void DispatchBoard::cancel(std::string_view planId, std::string reason) {
    for (auto& plan : plans_) {
        if (plan.planId == planId) {
            plan.status = FulfillmentStatus::Cancelled;
            FulfillmentIssue issue;
            issue.code = "cancelled";
            issue.message = std::move(reason);
            issue.blocking = true;
            plan.issues.push_back(std::move(issue));
            return;
        }
    }
}

std::vector<FulfillmentPlan> DispatchBoard::byStatus(FulfillmentStatus status) const {
    std::vector<FulfillmentPlan> out;
    for (const auto& plan : plans_) {
        if (plan.status == status) {
            out.push_back(plan);
        }
    }
    return out;
}

std::vector<FulfillmentPlan> DispatchBoard::requiringManualReview() const {
    std::vector<FulfillmentPlan> out;
    for (const auto& plan : plans_) {
        if (plan.manualReview || plan.risk == DeliveryRisk::High || plan.risk == DeliveryRisk::Blocked) {
            out.push_back(plan);
        }
    }
    return out;
}

std::map<std::string, int> DispatchBoard::countByCarrier() const {
    std::map<std::string, int> out;
    for (const auto& plan : plans_) {
        if (!plan.selectedQuote.carrierId.empty()) {
            out[plan.selectedQuote.carrierId] += 1;
        }
    }
    return out;
}

std::optional<FulfillmentPlan> DispatchBoard::find(std::string_view planId) const {
    for (const auto& plan : plans_) {
        if (plan.planId == planId) {
            return plan;
        }
    }
    return std::nullopt;
}

std::string deliveryModeName(DeliveryMode mode) {
    switch (mode) {
        case DeliveryMode::Pickup: return "pickup";
        case DeliveryMode::Rider: return "rider";
        case DeliveryMode::Courier: return "courier";
        case DeliveryMode::CooperativeTruck: return "cooperative_truck";
        case DeliveryMode::SellerDropoff: return "seller_dropoff";
        case DeliveryMode::BuyerArranged: return "buyer_arranged";
    }
    return "unknown";
}

std::string fulfillmentStatusName(FulfillmentStatus status) {
    switch (status) {
        case FulfillmentStatus::Draft: return "draft";
        case FulfillmentStatus::Quoted: return "quoted";
        case FulfillmentStatus::Reserved: return "reserved";
        case FulfillmentStatus::Packed: return "packed";
        case FulfillmentStatus::Dispatched: return "dispatched";
        case FulfillmentStatus::Delivered: return "delivered";
        case FulfillmentStatus::Failed: return "failed";
        case FulfillmentStatus::Cancelled: return "cancelled";
        case FulfillmentStatus::Returned: return "returned";
    }
    return "unknown";
}

std::string deliveryRiskName(DeliveryRisk risk) {
    switch (risk) {
        case DeliveryRisk::Low: return "low";
        case DeliveryRisk::Medium: return "medium";
        case DeliveryRisk::High: return "high";
        case DeliveryRisk::Blocked: return "blocked";
    }
    return "unknown";
}

std::string attemptOutcomeName(AttemptOutcome outcome) {
    switch (outcome) {
        case AttemptOutcome::Pending: return "pending";
        case AttemptOutcome::Successful: return "successful";
        case AttemptOutcome::FailedNoContact: return "failed_no_contact";
        case AttemptOutcome::FailedBadAddress: return "failed_bad_address";
        case AttemptOutcome::FailedWeather: return "failed_weather";
        case AttemptOutcome::FailedCapacity: return "failed_capacity";
        case AttemptOutcome::ReturnedToSeller: return "returned_to_seller";
    }
    return "unknown";
}

int packageWeight(const std::vector<PackageLine>& lines) {
    int total = 0;
    for (const auto& line : lines) {
        if (line.quantity > 0 && line.weightGrams > 0) {
            total += line.quantity * line.weightGrams;
        }
    }
    return total;
}

int packageItemCount(const std::vector<PackageLine>& lines) {
    int total = 0;
    for (const auto& line : lines) {
        if (line.quantity > 0) {
            total += line.quantity;
        }
    }
    return total;
}

bool containsPerishable(const std::vector<PackageLine>& lines) {
    for (const auto& line : lines) {
        if (line.perishable) {
            return true;
        }
    }
    return false;
}

bool containsLivestock(const std::vector<PackageLine>& lines) {
    for (const auto& line : lines) {
        if (line.livestock) {
            return true;
        }
    }
    return false;
}

bool containsFragile(const std::vector<PackageLine>& lines) {
    for (const auto& line : lines) {
        if (line.fragile) {
            return true;
        }
    }
    return false;
}

std::int64_t estimateBaseDeliveryCents(const FulfillmentRequest& request, DeliveryMode mode) {
    std::int64_t base = 0;
    switch (mode) {
        case DeliveryMode::Pickup: base = 0; break;
        case DeliveryMode::BuyerArranged: base = 5000; break;
        case DeliveryMode::SellerDropoff: base = 12000; break;
        case DeliveryMode::Rider: base = 18000; break;
        case DeliveryMode::Courier: base = 35000; break;
        case DeliveryMode::CooperativeTruck: base = 80000; break;
    }

    int weight = packageWeight(request.lines);
    base += static_cast<std::int64_t>(weight / 1000) * 500;
    base += static_cast<std::int64_t>(std::max(0, request.destination.distanceKm)) * 120;

    if (!sameCounty(request.origin.county, request.destination.county)) {
        base += 20000;
    }
    if (containsFragile(request.lines)) {
        base += 10000;
    }
    if (containsPerishable(request.lines)) {
        base += 12000;
    }
    if (containsLivestock(request.lines)) {
        base += 30000;
    }

    return base;
}

std::string fulfillmentPlanToText(const FulfillmentPlan& plan) {
    std::ostringstream os;
    os << "plan=" << plan.planId << "\n";
    os << "status=" << fulfillmentStatusName(plan.status) << "\n";
    os << "risk=" << deliveryRiskName(plan.risk) << "\n";
    os << "items=" << plan.itemCount << "\n";
    os << "weight=" << plan.totalWeightGrams << "\n";
    os << "quotes=" << plan.quotes.size() << "\n";
    os << "selected=" << plan.selectedQuote.carrierId << "\n";
    os << "selected_mode=" << deliveryModeName(plan.selectedQuote.mode) << "\n";
    os << "selected_eta=" << plan.selectedQuote.etaHours << "\n";
    os << "selected_price=" << plan.selectedQuote.priceCents << "\n";
    for (const auto& issue : plan.issues) {
        os << "issue=" << issue.code << "|" << issue.message << "|" << (issue.blocking ? "blocking" : "warning") << "\n";
    }
    for (const auto& attempt : plan.attempts) {
        os << "attempt=" << attempt.attemptId << "|" << attemptOutcomeName(attempt.outcome) << "|" << attempt.note << "\n";
    }
    return os.str();
}

std::map<std::string, int> summarizeIssues(const std::vector<FulfillmentPlan>& plans) {
    std::map<std::string, int> out;
    for (const auto& plan : plans) {
        for (const auto& issue : plan.issues) {
            out[issue.code] += 1;
        }
    }
    return out;
}

std::vector<FulfillmentPlan> filterHighRiskFulfillments(const std::vector<FulfillmentPlan>& plans) {
    std::vector<FulfillmentPlan> out;
    for (const auto& plan : plans) {
        if (plan.risk == DeliveryRisk::High || plan.risk == DeliveryRisk::Blocked || plan.manualReview) {
            out.push_back(plan);
        }
    }
    return out;
}

} // namespace sokomoja

