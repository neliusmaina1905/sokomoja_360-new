#pragma once
#include "sokomoja/auth_context.hpp"
#include "sokomoja/json_store.hpp"
#include <string>
#include <vector>

namespace sokomoja {

struct AuditEvent {
    std::string actorId;
    std::string action;
    std::string target;
    std::string details;
    std::string timestamp;

    JsonValue toJson() const;
};

class AuditLog {
public:
    void record(const AuthContext& actor, std::string action, std::string target, std::string details = {});
    const std::vector<AuditEvent>& events() const { return events_; }
    JsonValue toJson() const;
private:
    std::vector<AuditEvent> events_;
};

} // namespace sokomoja
