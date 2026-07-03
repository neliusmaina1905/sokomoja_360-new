#include "sokomoja/verification_workflow.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>

namespace sokomoja {

JsonValue VerificationWorkflowResult::toJson() const {
    JsonValue::array_type stagesJson;
    for (const auto& stage : stages) stagesJson.emplace_back(stage);
    JsonValue::array_type hints;
    for (const auto& hint : policy.acceptedHints) hints.emplace_back(hint);
    JsonValue::object_type policyJson;
    policyJson["documentType"] = JsonValue(policy.documentType);
    policyJson["requiresBack"] = JsonValue(policy.requiresBack);
    policyJson["allowImageFront"] = JsonValue(policy.allowImageFront);
    policyJson["allowPdfFront"] = JsonValue(policy.allowPdfFront);
    policyJson["maxCombinedBytes"] = JsonValue(static_cast<double>(policy.maxCombinedBytes));
    policyJson["acceptedHints"] = JsonValue(hints);
    JsonValue::object_type req;
    req["sellerId"] = JsonValue(request.sellerId);
    req["documentType"] = JsonValue(request.documentType);
    req["taxPin"] = JsonValue(request.taxPin);
    req["submittedAt"] = JsonValue(request.submittedAt);
    JsonValue::object_type obj;
    obj["request"] = JsonValue(req);
    obj["front"] = front.toJson();
    obj["back"] = back.toJson();
    obj["policy"] = JsonValue(policyJson);
    obj["validation"] = JsonValue(validation.summary());
    obj["stages"] = JsonValue(stagesJson);
    return JsonValue(obj);
}

VerificationWorkflow::VerificationWorkflow() {
    VerificationPolicyProfile national;
    national.documentType = "national_id";
    national.requiresBack = true;
    national.acceptedHints = {"front", "back", "id", "national"};
    policies_[national.documentType] = national;

    VerificationPolicyProfile passport;
    passport.documentType = "passport";
    passport.requiresBack = false;
    passport.allowPdfFront = true;
    passport.acceptedHints = {"passport", "bio", "identity"};
    policies_[passport.documentType] = passport;

    VerificationPolicyProfile business;
    business.documentType = "business_permit";
    business.requiresBack = false;
    business.allowPdfFront = true;
    business.maxCombinedBytes = 20 * 1024 * 1024;
    business.acceptedHints = {"permit", "license", "business"};
    policies_[business.documentType] = business;
}

VerificationPolicyProfile VerificationWorkflow::policyFor(const std::string& documentType) const {
    std::string key = util::toLower(util::trim(documentType));
    auto it = policies_.find(key);
    if (it != policies_.end()) return it->second;
    VerificationPolicyProfile fallback;
    fallback.documentType = key.empty() ? "unknown" : key;
    fallback.requiresBack = true;
    fallback.acceptedHints = {"legacy", "unknown"};
    return fallback;
}

VerificationWorkflowResult VerificationWorkflow::evaluate(std::string_view input) const {
    try {
        return evaluate(parseVerificationMetadata(input));
    } catch (const std::exception& e) {
        VerificationWorkflowResult result;
        result.validation.error("verification.workflow.parse", "body", e.what());
        result.stages.push_back("parse_failed");
        return result;
    }
}

VerificationWorkflowResult VerificationWorkflow::evaluate(const VerificationRequest& request) const {
    VerificationWorkflowResult result;
    result.request = request;
    result.stages.push_back("load_policy");
    result.policy = policyFor(request.documentType);
    result.stages.push_back("validate_request_fields");
    result.validation.merge(request.validate());
    result.stages.push_back("validate_front_upload");
    result.front = pipeline_.processOne(request.front, MediaKind::Document);
    result.validation.merge(result.front.decision.validation);
    result.stages.push_back("validate_back_upload");
    result.back = pipeline_.processOne(request.back, MediaKind::Document);
    if (result.policy.requiresBack) result.validation.merge(result.back.decision.validation);
    else if (!request.back.filename.empty() || !request.back.mimeType.empty()) result.validation.merge(result.back.decision.validation);
    std::int64_t combined = request.front.sizeBytes + request.back.sizeBytes;
    if (combined > result.policy.maxCombinedBytes) result.validation.error("verification.size.combined", "front/back", "combined document size exceeds policy");
    if (!result.policy.allowPdfFront && util::extensionOf(request.front.filename) == "pdf") result.validation.error("verification.front.pdf", "front", "PDF front image is not allowed for this document type");
    if (!result.policy.allowImageFront && result.front.extensionKind == MediaKind::Image) result.validation.error("verification.front.image", "front", "image front is not allowed for this document type");
    if (result.policy.requiresBack && request.back.filename.empty()) result.validation.error("verification.back.required", "back", "back side is required for document type");
    if (!request.taxPin.empty() && request.taxPin.size() < 7) result.validation.warning("verification.taxpin.short", "taxPin", "tax PIN looks shorter than expected");
    std::string frontName = util::toLower(request.front.filename);
    std::string backName = util::toLower(request.back.filename);
    if (frontName == backName && !frontName.empty()) result.validation.warning("verification.duplicate.file", "front/back", "front and back point to the same file name");
    bool hintFound = false;
    for (const auto& hint : result.policy.acceptedHints) {
        if (frontName.find(hint) != std::string::npos || backName.find(hint) != std::string::npos) hintFound = true;
    }
    if (!hintFound) result.validation.info("verification.hint.missing", "filename", "file names do not contain expected document hints, content review may still approve");
    result.stages.push_back("policy_reconciliation");
    return result;
}

} // namespace sokomoja
