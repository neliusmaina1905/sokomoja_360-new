#pragma once
#include "sokomoja/json_store.hpp"
#include "sokomoja/media_validator.hpp"
#include <string>
#include <vector>

namespace sokomoja {

struct UploadDecision {
    MediaMetadata metadata;
    MediaKind kind{MediaKind::Unknown};
    ValidationResult validation;
    std::string normalizedStoragePath;
};

class UploadProcessor {
public:
    explicit UploadProcessor(MediaValidator validator = MediaValidator{});
    MediaMetadata parseMetadata(std::string_view input) const;
    UploadDecision process(std::string_view input, MediaKind expected = MediaKind::Unknown) const;
    UploadDecision process(const MediaMetadata& metadata, MediaKind expected = MediaKind::Unknown) const;
    std::vector<UploadDecision> processBatch(std::string_view input, MediaKind expected = MediaKind::Unknown) const;

private:
    MediaValidator validator_;
};

} // namespace sokomoja
