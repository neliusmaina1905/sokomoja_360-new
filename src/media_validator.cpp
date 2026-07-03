#include "sokomoja/media_validator.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>

namespace sokomoja {

MediaValidator::MediaValidator(MediaPolicy policy) : policy_(std::move(policy)) {}

std::string mediaKindName(MediaKind kind) {
    switch (kind) {
        case MediaKind::Image: return "image";
        case MediaKind::Video: return "video";
        case MediaKind::Document: return "document";
        default: return "unknown";
    }
}

MediaKind parseMediaKind(const std::string& value) {
    std::string v = util::toLower(util::trim(value));
    if (v == "image" || v == "photo") return MediaKind::Image;
    if (v == "video") return MediaKind::Video;
    if (v == "document" || v == "doc") return MediaKind::Document;
    return MediaKind::Unknown;
}

MediaKind MediaValidator::classify(const MediaMetadata& media) const {
    std::string ext = util::extensionOf(media.filename);
    std::string mime = util::toLower(media.mimeType);
    if (util::startsWith(mime, "image/") || policy_.imageExtensions.count(ext)) return MediaKind::Image;
    if (util::startsWith(mime, "video/") || policy_.videoExtensions.count(ext)) return MediaKind::Video;
    if (mime == "application/pdf" || policy_.documentExtensions.count(ext)) return MediaKind::Document;
    return MediaKind::Unknown;
}

bool MediaValidator::extensionAllowed(const std::string& extension, MediaKind expected) const {
    std::string ext = util::toLower(extension);
    if (expected == MediaKind::Image) return policy_.imageExtensions.count(ext) > 0;
    if (expected == MediaKind::Video) return policy_.videoExtensions.count(ext) > 0;
    if (expected == MediaKind::Document) return policy_.documentExtensions.count(ext) > 0;
    return policy_.imageExtensions.count(ext) || policy_.videoExtensions.count(ext) || policy_.documentExtensions.count(ext);
}

bool MediaValidator::mimeAllowed(const std::string& mime, MediaKind expected) const {
    std::string m = util::toLower(util::trim(mime));
    if (m.empty()) return false;
    if (expected == MediaKind::Image) return util::startsWith(m, "image/");
    if (expected == MediaKind::Video) return util::startsWith(m, "video/");
    if (expected == MediaKind::Document) return m == "application/pdf" || util::startsWith(m, "image/");
    return util::startsWith(m, "image/") || util::startsWith(m, "video/") || m == "application/pdf";
}

std::int64_t MediaValidator::maxBytesFor(MediaKind kind) const {
    if (kind == MediaKind::Video) return policy_.maxVideoBytes;
    if (kind == MediaKind::Document) return policy_.maxDocumentBytes;
    return policy_.maxImageBytes;
}

ValidationResult MediaValidator::validate(const MediaMetadata& media, MediaKind expected) const {
    ValidationResult result;
    MediaKind observed = classify(media);
    MediaKind effective = expected == MediaKind::Unknown ? observed : expected;
    std::string ext = util::extensionOf(media.filename);
    std::string base = util::basename(media.filename);
    std::string normalized = util::normalizePath(media.path.empty() ? media.filename : media.path);

    if (util::trim(media.filename).empty()) result.error("media.filename.empty", "filename", "filename is required");
    if (base.find('\0') != std::string::npos) result.error("media.filename.nul", "filename", "filename contains NUL-like data");
    if (ext.empty()) result.error("media.extension.missing", "filename", "filename has no extension");
    else if (!extensionAllowed(ext, effective)) result.error("media.extension.disallowed", "filename", "extension ." + ext + " is not allowed for " + mediaKindName(effective));

    if (util::trim(media.mimeType).empty()) result.error("media.mime.empty", "mimeType", "MIME type is required");
    else if (!mimeAllowed(media.mimeType, effective)) result.error("media.mime.disallowed", "mimeType", "MIME type " + media.mimeType + " is not allowed for " + mediaKindName(effective));

    if (observed != MediaKind::Unknown && expected != MediaKind::Unknown && observed != expected) {
        bool documentImage = expected == MediaKind::Document && observed == MediaKind::Image;
        if (!documentImage) {
            result.error("media.kind.conflict", "mimeType", "metadata appears to be " + mediaKindName(observed) + " but expected " + mediaKindName(expected));
        }
    }

    if (media.sizeBytes < 0) result.error("media.size.negative", "sizeBytes", "file size cannot be negative");
    else if (media.sizeBytes == 0) result.warning("media.size.zero", "sizeBytes", "zero-byte metadata is accepted for migration review but should not be published");
    else if (media.sizeBytes > maxBytesFor(effective)) result.error("media.size.too_large", "sizeBytes", "file is larger than policy allows");

    if (normalized.find("../") != std::string::npos || util::startsWith(normalized, "..")) {
        result.warning("media.path.traversal", "path", "path contains parent-directory components and will need storage normalization");
    }
    if (!media.checksum.empty() && media.checksum.size() < 16) result.warning("media.checksum.short", "checksum", "checksum looks shorter than expected");
    return result;
}

} // namespace sokomoja
