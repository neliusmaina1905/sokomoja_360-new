#include "sokomoja/message_review_workflow.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>
#include <set>

namespace sokomoja {

JsonValue ConversationHealth::toJson() const {
    JsonValue::array_type warningArray;
    for (const auto& warning : warnings) warningArray.emplace_back(warning);
    JsonValue::object_type obj;
    obj["threadId"] = JsonValue(threadId);
    obj["messageCount"] = JsonValue(static_cast<double>(messageCount));
    obj["hasBuyerMessage"] = JsonValue(hasBuyerMessage);
    obj["hasSellerMessage"] = JsonValue(hasSellerMessage);
    obj["referencesListing"] = JsonValue(referencesListing);
    obj["warnings"] = JsonValue(warningArray);
    return JsonValue(obj);
}

JsonValue ReviewModerationDecision::toJson() const {
    JsonValue::array_type reasonsJson;
    for (const auto& reason : reasons) reasonsJson.emplace_back(reason);
    JsonValue::object_type obj;
    obj["reviewId"] = JsonValue(reviewId);
    obj["publishable"] = JsonValue(publishable);
    obj["needsModeration"] = JsonValue(needsModeration);
    obj["reasons"] = JsonValue(reasonsJson);
    obj["validation"] = JsonValue(validation.summary());
    return JsonValue(obj);
}

ConversationHealth MessageReviewWorkflow::analyzeThread(const MessageThread& thread) const {
    ConversationHealth health;
    health.threadId = thread.id;
    health.messageCount = thread.messages.size();
    health.referencesListing = !thread.listingId.empty();
    std::set<std::string> participants;
    for (const auto& message : thread.messages) {
        participants.insert(message.fromUserId);
        participants.insert(message.toUserId);
        if (!thread.buyerId.empty() && message.fromUserId == thread.buyerId) health.hasBuyerMessage = true;
        if (!thread.sellerId.empty() && message.fromUserId == thread.sellerId) health.hasSellerMessage = true;
        if (message.body.size() > 4000) health.warnings.push_back("large message body retained for moderation");
        if (util::trim(message.body).empty()) health.warnings.push_back("empty message body");
        if (message.listingId.empty() && !thread.listingId.empty()) health.warnings.push_back("message omitted listing id but thread supplies one");
    }
    if (thread.messages.empty()) health.warnings.push_back("thread has no messages");
    if (participants.size() > 3) health.warnings.push_back("thread contains more participants than normal buyer/seller conversation");
    if (!health.hasBuyerMessage) health.warnings.push_back("no buyer-originated message observed");
    if (!health.hasSellerMessage) health.warnings.push_back("no seller-originated message observed");
    if (!health.referencesListing) health.warnings.push_back("thread does not reference a listing");
    auto validation = thread.validate();
    for (const auto& issue : validation.issues) health.warnings.push_back(issue.field + ":" + issue.message);
    return health;
}

std::vector<ConversationHealth> MessageReviewWorkflow::analyzeThreads(const std::vector<MessageThread>& threads) const {
    std::vector<ConversationHealth> out;
    for (const auto& thread : threads) out.push_back(analyzeThread(thread));
    std::sort(out.begin(), out.end(), [](const ConversationHealth& a, const ConversationHealth& b) {
        if (a.warnings.size() == b.warnings.size()) return a.threadId < b.threadId;
        return a.warnings.size() > b.warnings.size();
    });
    return out;
}

ReviewModerationDecision MessageReviewWorkflow::moderateReview(const Review& review) const {
    ReviewModerationDecision decision;
    decision.reviewId = review.id;
    decision.validation.merge(review.validate());
    std::string comment = util::toLower(review.comment);
    std::vector<std::string> blocked = {"scam", "fake", "hate", "violence", "phone only", "off platform"};
    for (const auto& word : blocked) {
        if (comment.find(word) != std::string::npos) {
            decision.needsModeration = true;
            decision.reasons.push_back("comment contains moderation keyword: " + word);
        }
    }
    if (review.rating <= 1 && review.comment.size() < 8) {
        decision.needsModeration = true;
        decision.reasons.push_back("very low rating with little explanation");
    }
    if (review.rating >= 5 && util::trim(review.comment).empty()) decision.reasons.push_back("high rating with no comment");
    if (review.hidden) {
        decision.needsModeration = true;
        decision.reasons.push_back("review already hidden in source data");
    }
    decision.publishable = decision.validation.ok() && !decision.needsModeration;
    return decision;
}

std::vector<ReviewModerationDecision> MessageReviewWorkflow::moderateReviews(const std::vector<Review>& reviews) const {
    std::vector<ReviewModerationDecision> out;
    for (const auto& review : reviews) out.push_back(moderateReview(review));
    std::sort(out.begin(), out.end(), [](const ReviewModerationDecision& a, const ReviewModerationDecision& b) {
        if (a.needsModeration == b.needsModeration) return a.reviewId < b.reviewId;
        return a.needsModeration && !b.needsModeration;
    });
    return out;
}

JsonValue MessageReviewWorkflow::parseAndSummarize(std::string_view input) const {
    JsonValue::object_type obj;
    try {
        JsonValue root = parseJson(input);
        if (root.isObject() && (root["threads"].isArray() || root["messages"].isArray())) {
            std::vector<MessageThread> threads;
            if (root["threads"].isArray()) for (const auto& item : root["threads"].asArray()) threads.push_back(threadFromJson(item));
            if (root["messages"].isArray()) for (const auto& item : root["messages"].asArray()) threads.push_back(threadFromJson(item));
            JsonValue::array_type healthJson;
            for (const auto& health : analyzeThreads(threads)) healthJson.emplace_back(health.toJson());
            obj["threads"] = JsonValue(healthJson);
        }
        if (root.isObject() && root["reviews"].isArray()) {
            std::vector<Review> reviews;
            for (const auto& item : root["reviews"].asArray()) reviews.push_back(reviewFromJson(item));
            JsonValue::array_type moderationJson;
            for (const auto& decision : moderateReviews(reviews)) moderationJson.emplace_back(decision.toJson());
            obj["reviews"] = JsonValue(moderationJson);
        }
        if (root.isArray()) {
            std::vector<Review> reviews;
            for (const auto& item : root.asArray()) if (item.isObject() && item.contains("rating")) reviews.push_back(reviewFromJson(item));
            JsonValue::array_type moderationJson;
            for (const auto& decision : moderateReviews(reviews)) moderationJson.emplace_back(decision.toJson());
            obj["reviews"] = JsonValue(moderationJson);
        }
    } catch (const std::exception& e) {
        obj["error"] = JsonValue(e.what());
    }
    return JsonValue(obj);
}

} // namespace sokomoja
