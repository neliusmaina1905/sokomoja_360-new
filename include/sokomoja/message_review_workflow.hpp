#pragma once
#include "sokomoja/message_thread.hpp"
#include "sokomoja/review.hpp"
#include <map>
#include <string>
#include <vector>

namespace sokomoja {

struct ConversationHealth {
    std::string threadId;
    std::size_t messageCount{0};
    bool hasBuyerMessage{false};
    bool hasSellerMessage{false};
    bool referencesListing{false};
    std::vector<std::string> warnings;
    JsonValue toJson() const;
};

struct ReviewModerationDecision {
    std::string reviewId;
    bool publishable{false};
    bool needsModeration{false};
    std::vector<std::string> reasons;
    ValidationResult validation;
    JsonValue toJson() const;
};

class MessageReviewWorkflow {
public:
    ConversationHealth analyzeThread(const MessageThread& thread) const;
    std::vector<ConversationHealth> analyzeThreads(const std::vector<MessageThread>& threads) const;
    ReviewModerationDecision moderateReview(const Review& review) const;
    std::vector<ReviewModerationDecision> moderateReviews(const std::vector<Review>& reviews) const;
    JsonValue parseAndSummarize(std::string_view input) const;
};

} // namespace sokomoja
