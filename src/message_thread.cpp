#include "sokomoja/message_thread.hpp"
#include "sokomoja/util.hpp"

namespace sokomoja {

ValidationResult Message::validate() const {
    ValidationResult r;
    if (fromUserId.empty()) r.error("message.from.empty", "fromUserId", "sender is required");
    if (toUserId.empty()) r.error("message.to.empty", "toUserId", "recipient is required");
    if (util::compactWhitespace(body).empty()) r.error("message.body.empty", "body", "message body is required");
    if (body.size() > 8000) r.warning("message.body.long", "body", "message body is unusually long");
    return r;
}

JsonValue Message::toJson() const {
    JsonValue::object_type obj;
    obj["id"] = JsonValue(id); obj["fromUserId"] = JsonValue(fromUserId); obj["toUserId"] = JsonValue(toUserId);
    obj["listingId"] = JsonValue(listingId); obj["body"] = JsonValue(body); obj["createdAt"] = JsonValue(createdAt); obj["read"] = JsonValue(read);
    return JsonValue(obj);
}

ValidationResult MessageThread::validate() const {
    ValidationResult r;
    if (buyerId.empty()) r.warning("thread.buyer.empty", "buyerId", "buyer id missing on legacy thread");
    if (sellerId.empty()) r.warning("thread.seller.empty", "sellerId", "seller id missing on legacy thread");
    if (messages.empty()) r.warning("thread.messages.empty", "messages", "thread contains no messages");
    for (const auto& m : messages) r.merge(m.validate());
    return r;
}

JsonValue MessageThread::toJson() const {
    JsonValue::object_type obj;
    obj["id"] = JsonValue(id); obj["buyerId"] = JsonValue(buyerId); obj["sellerId"] = JsonValue(sellerId); obj["listingId"] = JsonValue(listingId);
    JsonValue::array_type arr; for (const auto& m : messages) arr.push_back(m.toJson()); obj["messages"] = JsonValue(arr);
    return JsonValue(obj);
}

Message messageFromJson(const JsonValue& value) {
    Message m;
    m.id = value["id"].asString(value["_id"].asString());
    m.fromUserId = value["fromUserId"].asString(value["from"].asString(value["sender"].asString()));
    m.toUserId = value["toUserId"].asString(value["to"].asString(value["recipient"].asString()));
    m.listingId = value["listingId"].asString(value["listing"].asString());
    m.body = util::compactWhitespace(value["body"].asString(value["message"].asString(value["text"].asString())));
    m.createdAt = value["createdAt"].asString(value["date"].asString());
    m.read = value["read"].asBool(false);
    return m;
}

MessageThread threadFromJson(const JsonValue& value) {
    MessageThread t;
    t.id = value["id"].asString(value["_id"].asString());
    t.buyerId = value["buyerId"].asString(value["buyer"].asString());
    t.sellerId = value["sellerId"].asString(value["seller"].asString());
    t.listingId = value["listingId"].asString(value["listing"].asString());
    if (value["messages"].isArray()) for (const auto& item : value["messages"].asArray()) t.messages.push_back(messageFromJson(item));
    else if (value["body"].isString() || value["message"].isString()) t.messages.push_back(messageFromJson(value));
    return t;
}

std::vector<MessageThread> threadsFromJsonText(std::string_view input) {
    JsonValue root = parseJson(input);
    std::vector<MessageThread> out;
    if (root.isArray()) for (const auto& item : root.asArray()) out.push_back(threadFromJson(item));
    else if (root["threads"].isArray()) for (const auto& item : root["threads"].asArray()) out.push_back(threadFromJson(item));
    else if (root.isObject()) out.push_back(threadFromJson(root));
    else throw ParseError("thread JSON must be object or array");
    return out;
}

} // namespace sokomoja
