#include "sokomoja/order.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <set>

namespace sokomoja {
namespace {

std::string lowerCopy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool blank(const std::string& value) {
    return value.find_first_not_of(" \t\r\n") == std::string::npos;
}

OrderIssue issue(std::string field, std::string code, std::string message) {
    OrderIssue out;
    out.field = std::move(field);
    out.code = std::move(code);
    out.message = std::move(message);
    return out;
}

bool isTerminal(OrderStatus status) {
    return status == OrderStatus::Cancelled || status == OrderStatus::Refunded || status == OrderStatus::Fulfilled;
}

bool isPaymentState(OrderStatus status) {
    return status == OrderStatus::PendingPayment || status == OrderStatus::Paid;
}

bool actorIsBuyer(const OrderRecord& order, const std::string& actorId) {
    return !actorId.empty() && actorId == order.buyerId;
}

bool actorIsSeller(const OrderRecord& order, const std::string& actorId) {
    return !actorId.empty() && actorId == order.sellerId;
}

bool actorIsAdmin(const std::string& actorId) {
    return actorId == "admin" || actorId.rfind("admin:", 0) == 0;
}

long long safeLineTotal(const OrderLine& line) {
    if (line.quantity <= 0 || line.unitPriceCents <= 0) {
        return 0;
    }
    return static_cast<long long>(line.quantity) * line.unitPriceCents;
}

void addAudit(std::vector<std::string>& audit, const std::string& text) {
    if (!text.empty()) {
        audit.push_back(text);
    }
}

} // namespace

std::string toString(OrderStatus status) {
    switch (status) {
        case OrderStatus::Draft:
            return "draft";
        case OrderStatus::PendingPayment:
            return "pending_payment";
        case OrderStatus::Paid:
            return "paid";
        case OrderStatus::Confirmed:
            return "confirmed";
        case OrderStatus::Fulfilled:
            return "fulfilled";
        case OrderStatus::Cancelled:
            return "cancelled";
        case OrderStatus::Disputed:
            return "disputed";
        case OrderStatus::Refunded:
            return "refunded";
    }
    return "draft";
}

OrderStatus parseOrderStatus(const std::string& value) {
    const std::string normalized = lowerCopy(value);
    if (normalized == "pending_payment" || normalized == "pending-payment") {
        return OrderStatus::PendingPayment;
    }
    if (normalized == "paid") {
        return OrderStatus::Paid;
    }
    if (normalized == "confirmed") {
        return OrderStatus::Confirmed;
    }
    if (normalized == "fulfilled") {
        return OrderStatus::Fulfilled;
    }
    if (normalized == "cancelled" || normalized == "canceled") {
        return OrderStatus::Cancelled;
    }
    if (normalized == "disputed") {
        return OrderStatus::Disputed;
    }
    if (normalized == "refunded") {
        return OrderStatus::Refunded;
    }
    return OrderStatus::Draft;
}

OrderTotals calculateOrderTotals(const OrderRecord& order) {
    OrderTotals totals;
    totals.deliveryFeeCents = std::max<long long>(0, order.deliveryFeeCents);
    totals.discountCents = std::max<long long>(0, order.discountCents);
    for (const auto& line : order.lines) {
        totals.subtotalCents += safeLineTotal(line);
        if (line.quantity > 0) {
            totals.itemCount += line.quantity;
        }
    }
    long long beforeDiscount = totals.subtotalCents + totals.deliveryFeeCents;
    totals.payableCents = std::max<long long>(0, beforeDiscount - totals.discountCents);
    return totals;
}

std::vector<OrderIssue> validateOrderForCreation(const OrderRecord& order) {
    std::vector<OrderIssue> issues;
    if (blank(order.orderId)) {
        issues.push_back(issue("orderId", "missing", "order id is required"));
    }
    if (blank(order.buyerId)) {
        issues.push_back(issue("buyerId", "missing", "buyer id is required"));
    }
    if (blank(order.sellerId)) {
        issues.push_back(issue("sellerId", "missing", "seller id is required"));
    }
    if (order.buyerId == order.sellerId && !blank(order.buyerId)) {
        issues.push_back(issue("sellerId", "self_purchase", "buyer cannot buy from the same seller profile"));
    }
    if (order.lines.empty()) {
        issues.push_back(issue("lines", "empty", "at least one line item is required"));
    }

    std::set<std::string> listingIds;
    for (std::size_t index = 0; index < order.lines.size(); ++index) {
        const auto& line = order.lines[index];
        const std::string prefix = "lines[" + std::to_string(index) + "]";
        if (blank(line.listingId)) {
            issues.push_back(issue(prefix + ".listingId", "missing", "listing id is required"));
        } else if (!listingIds.insert(line.listingId).second) {
            issues.push_back(issue(prefix + ".listingId", "duplicate", "duplicate listing in same order"));
        }
        if (line.quantity <= 0) {
            issues.push_back(issue(prefix + ".quantity", "invalid", "quantity must be positive"));
        }
        if (line.quantity > 10000) {
            issues.push_back(issue(prefix + ".quantity", "too_large", "quantity is above marketplace safety limit"));
        }
        if (line.unitPriceCents <= 0) {
            issues.push_back(issue(prefix + ".unitPriceCents", "invalid", "unit price must be positive"));
        }
        if (line.unitPriceCents > 100000000LL) {
            issues.push_back(issue(prefix + ".unitPriceCents", "too_large", "unit price is above marketplace safety limit"));
        }
        if (blank(line.category)) {
            issues.push_back(issue(prefix + ".category", "missing", "category is required for analytics"));
        }
        if (blank(line.county)) {
            issues.push_back(issue(prefix + ".county", "missing", "county is required for logistics"));
        }
    }

    const auto totals = calculateOrderTotals(order);
    if (order.discountCents > totals.subtotalCents + totals.deliveryFeeCents) {
        issues.push_back(issue("discountCents", "too_large", "discount cannot exceed subtotal plus delivery"));
    }
    if (totals.payableCents <= 0 && !order.lines.empty()) {
        issues.push_back(issue("payableCents", "zero", "payable amount must remain positive"));
    }
    return issues;
}

OrderTransitionResult validateOrderTransition(const OrderRecord& order, OrderStatus nextStatus, const std::string& actorId) {
    OrderTransitionResult result;
    result.from = order.status;
    result.to = nextStatus;

    if (order.status == nextStatus) {
        result.allowed = true;
        addAudit(result.auditEntries, "status unchanged: " + toString(order.status));
        return result;
    }

    if (isTerminal(order.status)) {
        result.issues.push_back(issue("status", "terminal", "terminal orders cannot transition"));
        return result;
    }

    const bool buyer = actorIsBuyer(order, actorId);
    const bool seller = actorIsSeller(order, actorId);
    const bool admin = actorIsAdmin(actorId);

    if (!buyer && !seller && !admin) {
        result.issues.push_back(issue("actorId", "unauthorized", "actor does not belong to the order"));
        return result;
    }

    switch (order.status) {
        case OrderStatus::Draft:
            result.allowed = nextStatus == OrderStatus::PendingPayment && buyer;
            break;
        case OrderStatus::PendingPayment:
            result.allowed = (nextStatus == OrderStatus::Paid && buyer) || (nextStatus == OrderStatus::Cancelled && (buyer || admin));
            break;
        case OrderStatus::Paid:
            result.allowed = (nextStatus == OrderStatus::Confirmed && seller) || (nextStatus == OrderStatus::Disputed && buyer) || (nextStatus == OrderStatus::Refunded && admin);
            break;
        case OrderStatus::Confirmed:
            result.allowed = (nextStatus == OrderStatus::Fulfilled && seller) || (nextStatus == OrderStatus::Disputed && buyer);
            break;
        case OrderStatus::Disputed:
            result.allowed = (nextStatus == OrderStatus::Refunded && admin) || (nextStatus == OrderStatus::Confirmed && admin);
            break;
        case OrderStatus::Fulfilled:
        case OrderStatus::Cancelled:
        case OrderStatus::Refunded:
            result.allowed = false;
            break;
    }

    if (!result.allowed) {
        result.issues.push_back(issue("status", "transition_denied", "transition from " + toString(order.status) + " to " + toString(nextStatus) + " is not allowed"));
    } else {
        addAudit(result.auditEntries, "transition " + toString(order.status) + " -> " + toString(nextStatus) + " by " + actorId);
    }
    return result;
}

bool canBuyerCancel(const OrderRecord& order, const std::string& buyerId) {
    if (!actorIsBuyer(order, buyerId)) {
        return false;
    }
    return order.status == OrderStatus::Draft || order.status == OrderStatus::PendingPayment;
}

bool canSellerFulfill(const OrderRecord& order, const std::string& sellerId) {
    if (!actorIsSeller(order, sellerId)) {
        return false;
    }
    return order.status == OrderStatus::Confirmed && order.sellerAcknowledged;
}

bool canRefund(const OrderRecord& order, long long requestedRefundCents) {
    if (requestedRefundCents <= 0) {
        return false;
    }
    if (order.status != OrderStatus::Paid && order.status != OrderStatus::Disputed) {
        return false;
    }
    const auto totals = calculateOrderTotals(order);
    const long long maxRefund = std::min(order.paidCents, totals.payableCents);
    return requestedRefundCents <= maxRefund;
}

OrderBookSummary summarizeOrders(const std::vector<OrderRecord>& orders) {
    OrderBookSummary summary;
    for (const auto& order : orders) {
        const auto totals = calculateOrderTotals(order);
        summary.totalOrders += 1;
        summary.grossCents += totals.payableCents;
        summary.countByStatus[toString(order.status)] += 1;
        summary.valueBySeller[order.sellerId] += totals.payableCents;
        for (const auto& line : order.lines) {
            summary.valueByCounty[line.county] += safeLineTotal(line);
            summary.quantityByCategory[line.category] += std::max(0, line.quantity);
        }
    }
    return summary;
}

std::string serializeOrderAudit(const OrderRecord& order) {
    std::ostringstream out;
    out << order.orderId << "|" << toString(order.status) << "|" << order.buyerId << "|" << order.sellerId;
    for (const auto& item : order.audit) {
        out << "\n- " << item;
    }
    return out.str();
}

} // namespace sokomoja

