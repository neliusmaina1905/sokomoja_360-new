#pragma once
#include "sokomoja/upload_processor.hpp"
#include <string>

namespace sokomoja {

struct VerificationRequest {
    std::string sellerId;
    std::string documentType;
    MediaMetadata front;
    MediaMetadata back;
    std::string taxPin;
    std::string submittedAt;

    ValidationResult validate() const;
};

VerificationRequest parseVerificationMetadata(std::string_view input);
VerificationRequest makeVerificationRequest(std::string frontFile, std::string backFile, std::string documentType);

} // namespace sokomoja
