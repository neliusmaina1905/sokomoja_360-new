#pragma once

#include <map>
#include <string>
#include <vector>

namespace sokomoja {

enum class OrderStatus {
    Draft,
    PendingPayment,
    Paid,
    Confirmed,
    Fulfilled,
    Cancelled,
    Disputed,
    Refunded
};

struct OrderLine {
    std::string listingId;
    std::string category;
    std::string county;
    int quantity = 0;
    long long unitPriceCents = 0;
};

struct OrderRecord {
    std::string orderId;
    std::string buyerId;
    std::string sellerId;
    std::string createdBy;
    OrderStatus status = OrderStatus::Draft;
    std::vector<OrderLine> lines;
    std::vector<std::string> audit;
    long long deliveryFeeCents = 0;
    long long discountCents = 0;
    long long paidCents = 0;
    bool sellerAcknowledged = false;
    bool buyerConfirmedReceipt = false;
};

struct OrderIssue {
    std::string field;
    std::string code;
    std::string message;
};

struct OrderTotals {
    long long subtotalCents = 0;
    long long deliveryFeeCents = 0;
    long long discountCents = 0;
    long long payableCents = 0;
    int itemCount = 0;
};

struct OrderTransitionResult {
    bool allowed = false;
    OrderStatus from = OrderStatus::Draft;
    OrderStatus to = OrderStatus::Draft;
    std::vector<OrderIssue> issues;
    std::vector<std::string> auditEntries;
};

struct OrderBookSummary {
    int totalOrders = 0;
    long long grossCents = 0;
    std::map<std::string, int> countByStatus;
    std::map<std::string, long long> valueBySeller;
    std::map<std::string, long long> valueByCounty;
    std::map<std::string, int> quantityByCategory;
};

std::string toString(OrderStatus status);
OrderStatus parseOrderStatus(const std::string& value);
OrderTotals calculateOrderTotals(const OrderRecord& order);
std::vector<OrderIssue> validateOrderForCreation(const OrderRecord& order);
OrderTransitionResult validateOrderTransition(const OrderRecord& order, OrderStatus nextStatus, const std::string& actorId);
bool canBuyerCancel(const OrderRecord& order, const std::string& buyerId);
bool canSellerFulfill(const OrderRecord& order, const std::string& sellerId);
bool canRefund(const OrderRecord& order, long long requestedRefundCents);
OrderBookSummary summarizeOrders(const std::vector<OrderRecord>& orders);
std::string serializeOrderAudit(const OrderRecord& order);

} // namespace sokomoja

