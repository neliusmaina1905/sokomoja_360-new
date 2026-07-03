#include "sokomoja/inventory.hpp"

#include <algorithm>
#include <sstream>

namespace sokomoja {
namespace {

InventoryIssue issue(std::string code, std::string message) {
    InventoryIssue out;
    out.code = std::move(code);
    out.message = std::move(message);
    return out;
}

bool blank(const std::string& value) {
    return value.find_first_not_of(" \t\r\n") == std::string::npos;
}

int activeReservedFor(const std::vector<ReservationRecord>& reservations, const std::string& listingId, long long now) {
    int total = 0;
    for (const auto& item : reservations) {
        if (item.listingId == listingId && item.status == ReservationStatus::Active && item.expiresAt > now) {
            total += std::max(0, item.quantity);
        }
    }
    return total;
}

void addAudit(std::vector<std::string>& audit, const std::string& text) {
    if (!text.empty()) {
        audit.push_back(text);
    }
}

} // namespace

std::string toString(ReservationStatus status) {
    switch (status) {
        case ReservationStatus::Active:
            return "active";
        case ReservationStatus::Released:
            return "released";
        case ReservationStatus::Expired:
            return "expired";
        case ReservationStatus::Consumed:
            return "consumed";
    }
    return "active";
}

std::vector<InventoryIssue> validateInventoryRecord(const InventoryRecord& record) {
    std::vector<InventoryIssue> issues;
    if (blank(record.listingId)) {
        issues.push_back(issue("missing_listing", "listing id is required"));
    }
    if (blank(record.sellerId)) {
        issues.push_back(issue("missing_seller", "seller id is required"));
    }
    if (record.available < 0) {
        issues.push_back(issue("negative_available", "available stock cannot be negative"));
    }
    if (record.reserved < 0) {
        issues.push_back(issue("negative_reserved", "reserved stock cannot be negative"));
    }
    if (record.sold < 0) {
        issues.push_back(issue("negative_sold", "sold stock cannot be negative"));
    }
    if (record.lowStockThreshold < 0) {
        issues.push_back(issue("negative_low_stock", "low stock threshold cannot be negative"));
    }
    if (!record.backorderAllowed && record.reserved > record.available) {
        issues.push_back(issue("reserved_exceeds_available", "reserved stock exceeds available stock"));
    }
    return issues;
}

InventoryDecision reserveInventory(const InventoryRecord& record, const std::string& reservationId, const std::string& buyerId, int quantity, long long now, long long ttlSeconds) {
    InventoryDecision decision;
    decision.record = record;
    decision.reservation.reservationId = reservationId;
    decision.reservation.listingId = record.listingId;
    decision.reservation.buyerId = buyerId;
    decision.reservation.quantity = quantity;
    decision.reservation.createdAt = now;
    decision.reservation.expiresAt = now + std::max<long long>(1, ttlSeconds);

    for (const auto& item : validateInventoryRecord(record)) {
        decision.issues.push_back(item);
    }
    if (blank(reservationId)) {
        decision.issues.push_back(issue("missing_reservation", "reservation id is required"));
    }
    if (blank(buyerId)) {
        decision.issues.push_back(issue("missing_buyer", "buyer id is required"));
    }
    if (quantity <= 0) {
        decision.issues.push_back(issue("invalid_quantity", "reservation quantity must be positive"));
    }
    if (ttlSeconds <= 0) {
        decision.issues.push_back(issue("invalid_ttl", "reservation ttl must be positive"));
    }
    if (!record.backorderAllowed && quantity > record.available - record.reserved) {
        decision.issues.push_back(issue("insufficient_stock", "reservation would oversell listing"));
    }

    if (!decision.issues.empty()) {
        return decision;
    }

    decision.accepted = true;
    decision.record.reserved += quantity;
    decision.reservation.status = ReservationStatus::Active;
    addAudit(decision.audit, "reserved " + std::to_string(quantity) + " units for " + buyerId);
    return decision;
}

InventoryDecision releaseReservation(const InventoryRecord& record, ReservationRecord reservation, const std::string& actorId) {
    InventoryDecision decision;
    decision.record = record;
    decision.reservation = reservation;

    if (blank(actorId)) {
        decision.issues.push_back(issue("missing_actor", "actor id is required"));
    }
    if (reservation.status != ReservationStatus::Active) {
        decision.issues.push_back(issue("not_active", "only active reservations can be released"));
    }
    if (reservation.listingId != record.listingId) {
        decision.issues.push_back(issue("listing_mismatch", "reservation does not belong to inventory record"));
    }

    if (!decision.issues.empty()) {
        return decision;
    }

    decision.accepted = true;
    decision.record.reserved = std::max(0, record.reserved - std::max(0, reservation.quantity));
    decision.reservation.status = ReservationStatus::Released;
    addAudit(decision.audit, "released reservation " + reservation.reservationId + " by " + actorId);
    return decision;
}

InventoryDecision consumeReservation(const InventoryRecord& record, ReservationRecord reservation, const std::string& orderId) {
    InventoryDecision decision;
    decision.record = record;
    decision.reservation = reservation;

    if (blank(orderId)) {
        decision.issues.push_back(issue("missing_order", "order id is required"));
    }
    if (reservation.status != ReservationStatus::Active) {
        decision.issues.push_back(issue("not_active", "only active reservations can be consumed"));
    }
    if (reservation.listingId != record.listingId) {
        decision.issues.push_back(issue("listing_mismatch", "reservation does not belong to inventory record"));
    }
    if (!record.backorderAllowed && reservation.quantity > record.available) {
        decision.issues.push_back(issue("insufficient_stock", "reservation exceeds current available stock"));
    }

    if (!decision.issues.empty()) {
        return decision;
    }

    const int quantity = std::max(0, reservation.quantity);
    decision.accepted = true;
    decision.record.available = std::max(0, record.available - quantity);
    decision.record.reserved = std::max(0, record.reserved - quantity);
    decision.record.sold += quantity;
    decision.reservation.status = ReservationStatus::Consumed;
    addAudit(decision.audit, "consumed reservation " + reservation.reservationId + " for order " + orderId);
    return decision;
}

InventoryRecord reconcileInventory(InventoryRecord record, const std::vector<ReservationRecord>& reservations, long long now) {
    const int active = activeReservedFor(reservations, record.listingId, now);
    record.reserved = std::max(0, active);
    if (!record.backorderAllowed && record.reserved > record.available) {
        record.reserved = record.available;
    }
    return record;
}

InventorySummary summarizeInventory(const std::vector<InventoryRecord>& records) {
    InventorySummary summary;
    for (const auto& record : records) {
        summary.listings += 1;
        summary.totalAvailable += std::max(0, record.available);
        summary.totalReserved += std::max(0, record.reserved);
        summary.totalSold += std::max(0, record.sold);
        summary.availableByCounty[record.county] += std::max(0, record.available);
        if (isLowStock(record)) {
            summary.lowStockByCategory[record.category] += 1;
        }
    }
    return summary;
}

bool isLowStock(const InventoryRecord& record) {
    if (record.lowStockThreshold <= 0) {
        return false;
    }
    return record.available - record.reserved <= record.lowStockThreshold;
}

bool wouldOversell(const InventoryRecord& record, int requestedQuantity) {
    if (requestedQuantity <= 0) {
        return true;
    }
    if (record.backorderAllowed) {
        return false;
    }
    return requestedQuantity > record.available - record.reserved;
}

} // namespace sokomoja

