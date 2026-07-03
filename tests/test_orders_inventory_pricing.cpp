#include "test_common.hpp"
#include "sokomoja/order.hpp"
#include "sokomoja/inventory.hpp"
#include "sokomoja/pricing.hpp"
#include "sokomoja/notification.hpp"

#include <vector>

int main() {
    sokomoja::OrderRecord order;
    order.orderId = "order-1";
    order.buyerId = "buyer-1";
    order.sellerId = "seller-1";
    order.status = sokomoja::OrderStatus::PendingPayment;
    order.deliveryFeeCents = 200;
    order.lines.push_back({"listing-1", "maize", "Baringo", 3, 1000});
    auto orderIssues = sokomoja::validateOrderForCreation(order);
    CHECK_TRUE(orderIssues.empty());
    auto totals = sokomoja::calculateOrderTotals(order);
    CHECK_TRUE(totals.payableCents == 3200);
    auto transition = sokomoja::validateOrderTransition(order, sokomoja::OrderStatus::Paid, "buyer-1");
    CHECK_TRUE(transition.allowed);

    sokomoja::InventoryRecord inventory;
    inventory.listingId = "listing-1";
    inventory.sellerId = "seller-1";
    inventory.county = "Baringo";
    inventory.category = "maize";
    inventory.available = 10;
    inventory.lowStockThreshold = 2;
    auto reserve = sokomoja::reserveInventory(inventory, "res-1", "buyer-1", 4, 100, 60);
    CHECK_TRUE(reserve.accepted);
    CHECK_TRUE(reserve.record.reserved == 4);
    CHECK_TRUE(!sokomoja::wouldOversell(reserve.record, 3));

    sokomoja::PricingInput input;
    input.category = "maize";
    input.county = "Baringo";
    input.sellerTier = "verified";
    input.quantity = 60;
    input.unitPriceCents = 500;
    input.couponCode = "countyfair";
    input.buyerIsVerified = true;
    input.sellerPromotionActive = true;
    auto quote = sokomoja::quotePrice(input);
    CHECK_TRUE(quote.issues.empty());
    CHECK_TRUE(quote.totalCents > quote.subtotalCents);

    sokomoja::NotificationTemplate templ;
    templ.templateId = "order-created";
    templ.subject = "Order {{orderId}} created";
    templ.body = "Hello {{buyer}}, your order {{orderId}} is pending.";
    templ.requiredPlaceholders = {"orderId", "buyer"};
    sokomoja::NotificationEvent event;
    event.eventKey = "order-1-created";
    event.eventType = "order.created";
    event.recipientId = "buyer-1";
    event.recipientAddress = "buyer@example.test";
    event.variables["orderId"] = "order-1";
    event.variables["buyer"] = "Amina";
    auto outbox = sokomoja::createOutboxRecord(templ, event, 1000);
    CHECK_TRUE(outbox.errors.empty());
    CHECK_TRUE(outbox.subject.find("order-1") != std::string::npos);

    return 0;
}

