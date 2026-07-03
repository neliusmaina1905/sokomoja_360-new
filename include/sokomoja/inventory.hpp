#pragma once

#include <map>
#include <string>
#include <vector>

namespace sokomoja {

enum class ReservationStatus {
    Active,
    Released,
    Expired,
    Consumed
};

struct InventoryRecord {
    std::string listingId;
    std::string sellerId;
    std::string county;
    std::string category;
    int available = 0;
    int reserved = 0;
    int sold = 0;
    int lowStockThreshold = 0;
    bool backorderAllowed = false;
};

struct ReservationRecord {
    std::string reservationId;
    std::string listingId;
    std::string buyerId;
    int quantity = 0;
    long long createdAt = 0;
    long long expiresAt = 0;
    ReservationStatus status = ReservationStatus::Active;
};

struct InventoryIssue {
    std::string code;
    std::string message;
};

struct InventoryDecision {
    bool accepted = false;
    InventoryRecord record;
    ReservationRecord reservation;
    std::vector<InventoryIssue> issues;
    std::vector<std::string> audit;
};

struct InventorySummary {
    int listings = 0;
    int totalAvailable = 0;
    int totalReserved = 0;
    int totalSold = 0;
    std::map<std::string, int> availableByCounty;
    std::map<std::string, int> lowStockByCategory;
};

std::string toString(ReservationStatus status);
std::vector<InventoryIssue> validateInventoryRecord(const InventoryRecord& record);
InventoryDecision reserveInventory(const InventoryRecord& record, const std::string& reservationId, const std::string& buyerId, int quantity, long long now, long long ttlSeconds);
InventoryDecision releaseReservation(const InventoryRecord& record, ReservationRecord reservation, const std::string& actorId);
InventoryDecision consumeReservation(const InventoryRecord& record, ReservationRecord reservation, const std::string& orderId);
InventoryRecord reconcileInventory(InventoryRecord record, const std::vector<ReservationRecord>& reservations, long long now);
InventorySummary summarizeInventory(const std::vector<InventoryRecord>& records);
bool isLowStock(const InventoryRecord& record);
bool wouldOversell(const InventoryRecord& record, int requestedQuantity);

} // namespace sokomoja

