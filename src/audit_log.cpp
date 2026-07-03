#include "sokomoja/audit_log.hpp"
#include <chrono>

namespace sokomoja {

JsonValue AuditEvent::toJson() const {
    JsonValue::object_type obj;
    obj["actorId"] = JsonValue(actorId); obj["action"] = JsonValue(action); obj["target"] = JsonValue(target); obj["details"] = JsonValue(details); obj["timestamp"] = JsonValue(timestamp);
    return JsonValue(obj);
}

void AuditLog::record(const AuthContext& actor, std::string action, std::string target, std::string details) {
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    events_.push_back({actor.userId, std::move(action), std::move(target), std::move(details), std::to_string(now)});
}

JsonValue AuditLog::toJson() const {
    JsonValue::array_type arr;
    for (const auto& event : events_) arr.push_back(event.toJson());
    return JsonValue(arr);
}

} // namespace sokomoja
