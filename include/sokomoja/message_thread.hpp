#pragma once
#include "sokomoja/errors.hpp"
#include "sokomoja/json_store.hpp"
#include <string>
#include <vector>

namespace sokomoja {

struct Message {
    std::string id;
    std::string fromUserId;
    std::string toUserId;
    std::string listingId;
    std::string body;
    std::string createdAt;
    bool read{false};

    ValidationResult validate() const;
    JsonValue toJson() const;
};

struct MessageThread {
    std::string id;
    std::string buyerId;
    std::string sellerId;
    std::string listingId;
    std::vector<Message> messages;

    ValidationResult validate() const;
    JsonValue toJson() const;
};

Message messageFromJson(const JsonValue& value);
MessageThread threadFromJson(const JsonValue& value);
std::vector<MessageThread> threadsFromJsonText(std::string_view input);

} // namespace sokomoja
