#pragma once
#include "sokomoja/upload_processor.hpp"
#include <map>
#include <string>
#include <vector>

namespace sokomoja {

enum class UploadRisk { Low, Medium, High, Quarantine };

struct ReconciledUpload {
    UploadDecision decision;
    MediaKind extensionKind{MediaKind::Unknown};
    MediaKind mimeKind{MediaKind::Unknown};
    UploadRisk risk{UploadRisk::Low};
    std::vector<std::string> stages;
    std::vector<std::string> notes;
    JsonValue toJson() const;
};

struct UploadBatchReport {
    std::vector<ReconciledUpload> uploads;
    std::map<std::string, std::size_t> byKind;
    std::map<std::string, std::size_t> byRisk;
    ValidationResult validation;
    JsonValue toJson() const;
};

class UploadPipeline {
public:
    explicit UploadPipeline(MediaPolicy policy = {});
    ReconciledUpload processOne(std::string_view input, MediaKind expected = MediaKind::Unknown) const;
    ReconciledUpload processOne(const MediaMetadata& metadata, MediaKind expected = MediaKind::Unknown) const;
    UploadBatchReport processBatch(std::string_view input, MediaKind expected = MediaKind::Unknown) const;
    UploadBatchReport processJsonBatch(const JsonValue& value, MediaKind expected = MediaKind::Unknown) const;
    std::string storageKeyFor(const MediaMetadata& metadata, MediaKind kind) const;
    MediaKind kindFromExtension(const std::string& filename) const;
    MediaKind kindFromMime(const std::string& mime) const;
private:
    MediaPolicy policy_;
    MediaValidator validator_;
    UploadProcessor processor_;
};

std::string uploadRiskName(UploadRisk risk);
UploadRisk combineUploadRisk(const ValidationResult& validation, MediaKind extensionKind, MediaKind mimeKind, std::int64_t sizeBytes);

} // namespace sokomoja
