#include "sokomoja/notification.hpp"

#include <algorithm>
#include <set>
#include <sstream>

namespace sokomoja {
namespace {

bool blank(const std::string& value) {
    return value.find_first_not_of(" \t\r\n") == std::string::npos;
}

std::string makeOutboxId(const NotificationEvent& event, NotificationChannel channel) {
    return event.eventKey + ":" + event.recipientId + ":" + toString(channel);
}

long long retryDelaySeconds(int attempts) {
    if (attempts <= 0) {
        return 60;
    }
    if (attempts == 1) {
        return 300;
    }
    if (attempts == 2) {
        return 900;
    }
    return 3600;
}

} // namespace

std::string toString(NotificationChannel channel) {
    switch (channel) {
        case NotificationChannel::Email:
            return "email";
        case NotificationChannel::Sms:
            return "sms";
        case NotificationChannel::InApp:
            return "in_app";
    }
    return "email";
}

std::string toString(OutboxStatus status) {
    switch (status) {
        case OutboxStatus::Pending:
            return "pending";
        case OutboxStatus::Sent:
            return "sent";
        case OutboxStatus::Failed:
            return "failed";
        case OutboxStatus::Suppressed:
            return "suppressed";
    }
    return "pending";
}

std::string renderTemplateText(const std::string& text, const std::map<std::string, std::string>& variables, std::vector<std::string>& missing) {
    std::ostringstream out;
    for (std::size_t i = 0; i < text.size();) {
        if (i + 3 < text.size() && text[i] == '{' && text[i + 1] == '{') {
            const auto end = text.find("}}", i + 2);
            if (end == std::string::npos) {
                out << text.substr(i);
                break;
            }
            const std::string key = text.substr(i + 2, end - (i + 2));
            const auto it = variables.find(key);
            if (it == variables.end()) {
                missing.push_back(key);
                out << "{{" << key << "}}";
            } else {
                out << it->second;
            }
            i = end + 2;
        } else {
            out << text[i];
            ++i;
        }
    }
    return out.str();
}

OutboxRecord createOutboxRecord(const NotificationTemplate& templ, const NotificationEvent& event, long long now) {
    OutboxRecord record;
    record.eventKey = event.eventKey;
    record.recipientId = event.recipientId;
    record.channel = templ.channel;
    record.status = OutboxStatus::Pending;
    record.outboxId = makeOutboxId(event, templ.channel);
    record.nextAttemptAt = now;

    if (blank(event.eventKey)) {
        record.errors.push_back("event key is required");
    }
    if (blank(event.recipientId)) {
        record.errors.push_back("recipient id is required");
    }
    if (blank(event.recipientAddress) && templ.channel != NotificationChannel::InApp) {
        record.errors.push_back("recipient address is required");
    }

    std::vector<std::string> missing;
    record.subject = renderTemplateText(templ.subject, event.variables, missing);
    record.body = renderTemplateText(templ.body, event.variables, missing);

    for (const auto& required : templ.requiredPlaceholders) {
        if (event.variables.find(required) == event.variables.end()) {
            missing.push_back(required);
        }
    }

    std::sort(missing.begin(), missing.end());
    missing.erase(std::unique(missing.begin(), missing.end()), missing.end());
    for (const auto& item : missing) {
        record.errors.push_back("missing placeholder: " + item);
    }

    if (!record.errors.empty()) {
        record.status = OutboxStatus::Suppressed;
    }
    return record;
}

std::vector<OutboxRecord> dedupeOutbox(const std::vector<OutboxRecord>& records) {
    std::vector<OutboxRecord> out;
    std::set<std::string> seen;
    for (const auto& record : records) {
        const std::string key = record.eventKey + "|" + record.recipientId + "|" + toString(record.channel);
        if (seen.insert(key).second) {
            out.push_back(record);
        }
    }
    return out;
}

std::vector<OutboxRecord> selectDueOutbox(const std::vector<OutboxRecord>& records, long long now, int limit) {
    std::vector<OutboxRecord> due;
    for (const auto& record : records) {
        if (record.status == OutboxStatus::Pending && record.nextAttemptAt <= now) {
            due.push_back(record);
        }
    }
    std::sort(due.begin(), due.end(), [](const OutboxRecord& a, const OutboxRecord& b) {
        if (a.attempts != b.attempts) {
            return a.attempts < b.attempts;
        }
        return a.outboxId < b.outboxId;
    });
    if (limit >= 0 && static_cast<int>(due.size()) > limit) {
        due.resize(static_cast<std::size_t>(limit));
    }
    return due;
}

OutboxRecord markDeliveryFailure(OutboxRecord record, std::string error, long long now) {
    record.attempts += 1;
    record.errors.push_back(std::move(error));
    if (record.attempts >= 5) {
        record.status = OutboxStatus::Failed;
    } else {
        record.status = OutboxStatus::Pending;
        record.nextAttemptAt = now + retryDelaySeconds(record.attempts);
    }
    return record;
}

OutboxRecord markDeliverySuccess(OutboxRecord record) {
    record.status = OutboxStatus::Sent;
    record.errors.clear();
    return record;
}

std::map<std::string, int> summarizeOutboxByStatus(const std::vector<OutboxRecord>& records) {
    std::map<std::string, int> summary;
    for (const auto& record : records) {
        summary[toString(record.status)] += 1;
        summary[toString(record.channel)] += 1;
    }
    return summary;
}

} // namespace sokomoja

