#pragma once

#include <map>
#include <string>
#include <vector>

namespace sokomoja {

enum class NotificationChannel {
    Email,
    Sms,
    InApp
};

enum class OutboxStatus {
    Pending,
    Sent,
    Failed,
    Suppressed
};

struct NotificationTemplate {
    std::string templateId;
    NotificationChannel channel = NotificationChannel::Email;
    std::string subject;
    std::string body;
    std::vector<std::string> requiredPlaceholders;
};

struct NotificationEvent {
    std::string eventKey;
    std::string eventType;
    std::string recipientId;
    std::string recipientAddress;
    std::map<std::string, std::string> variables;
    int priority = 0;
};

struct OutboxRecord {
    std::string outboxId;
    std::string eventKey;
    std::string recipientId;
    NotificationChannel channel = NotificationChannel::Email;
    OutboxStatus status = OutboxStatus::Pending;
    std::string subject;
    std::string body;
    int attempts = 0;
    long long nextAttemptAt = 0;
    std::vector<std::string> errors;
};

std::string toString(NotificationChannel channel);
std::string toString(OutboxStatus status);
std::string renderTemplateText(const std::string& text, const std::map<std::string, std::string>& variables, std::vector<std::string>& missing);
OutboxRecord createOutboxRecord(const NotificationTemplate& templ, const NotificationEvent& event, long long now);
std::vector<OutboxRecord> dedupeOutbox(const std::vector<OutboxRecord>& records);
std::vector<OutboxRecord> selectDueOutbox(const std::vector<OutboxRecord>& records, long long now, int limit);
OutboxRecord markDeliveryFailure(OutboxRecord record, std::string error, long long now);
OutboxRecord markDeliverySuccess(OutboxRecord record);
std::map<std::string, int> summarizeOutboxByStatus(const std::vector<OutboxRecord>& records);

} // namespace sokomoja

