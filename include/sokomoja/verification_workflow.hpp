#pragma once
#include "sokomoja/upload_pipeline.hpp"
#include "sokomoja/verification.hpp"
#include <map>
#include <string>
#include <vector>

namespace sokomoja {

struct VerificationPolicyProfile {
    std::string documentType;
    bool requiresBack{true};
    bool allowImageFront{true};
    bool allowPdfFront{true};
    std::int64_t maxCombinedBytes{15 * 1024 * 1024};
    std::vector<std::string> acceptedHints;
};

struct VerificationWorkflowResult {
    VerificationRequest request;
    ReconciledUpload front;
    ReconciledUpload back;
    VerificationPolicyProfile policy;
    ValidationResult validation;
    std::vector<std::string> stages;
    JsonValue toJson() const;
};

class VerificationWorkflow {
public:
    VerificationWorkflow();
    VerificationWorkflowResult evaluate(std::string_view input) const;
    VerificationWorkflowResult evaluate(const VerificationRequest& request) const;
    VerificationPolicyProfile policyFor(const std::string& documentType) const;
    std::map<std::string, VerificationPolicyProfile> policies() const { return policies_; }
private:
    std::map<std::string, VerificationPolicyProfile> policies_;
    UploadPipeline pipeline_;
};

} // namespace sokomoja
