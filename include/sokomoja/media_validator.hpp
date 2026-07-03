#pragma once
#include "sokomoja/errors.hpp"
#include <cstdint>
#include <map>
#include <set>
#include <string>

namespace sokomoja {

enum class MediaKind { Unknown, Image, Video, Document };

struct MediaMetadata {
    std::string filename;
    std::string mimeType;
    std::int64_t sizeBytes{0};
    std::string path;
    std::string checksum;
    std::map<std::string, std::string> extra;
};

struct MediaPolicy {
    std::int64_t maxImageBytes{5 * 1024 * 1024};
    std::int64_t maxVideoBytes{50 * 1024 * 1024};
    std::int64_t maxDocumentBytes{10 * 1024 * 1024};
    std::set<std::string> imageExtensions{"jpg", "jpeg", "png", "webp", "gif"};
    std::set<std::string> videoExtensions{"mp4", "mov", "webm", "mkv"};
    std::set<std::string> documentExtensions{"pdf", "jpg", "jpeg", "png", "webp"};
};

class MediaValidator {
public:
    explicit MediaValidator(MediaPolicy policy = {});
    MediaKind classify(const MediaMetadata& media) const;
    ValidationResult validate(const MediaMetadata& media, MediaKind expected = MediaKind::Unknown) const;
    bool extensionAllowed(const std::string& extension, MediaKind expected) const;
    bool mimeAllowed(const std::string& mime, MediaKind expected) const;
    std::int64_t maxBytesFor(MediaKind kind) const;

private:
    MediaPolicy policy_;
};

std::string mediaKindName(MediaKind kind);
MediaKind parseMediaKind(const std::string& value);

} // namespace sokomoja
