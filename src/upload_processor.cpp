#include "sokomoja/upload_processor.hpp"
#include "sokomoja/util.hpp"
#include <sstream>

namespace sokomoja {

UploadProcessor::UploadProcessor(MediaValidator validator) : validator_(std::move(validator)) {}

MediaMetadata UploadProcessor::parseMetadata(std::string_view input) const {
    MediaMetadata meta;
    std::string text = util::trim(input);
    if (text.empty()) return meta;

    std::string jsonError;
    if (text.front() == '{') {
        if (auto json = tryParseJson(text, &jsonError)) {
            meta.filename = (*json)["filename"].asString((*json)["name"].asString());
            meta.mimeType = (*json)["mimeType"].asString((*json)["mime"].asString((*json)["type"].asString()));
            meta.sizeBytes = static_cast<std::int64_t>((*json)["sizeBytes"].asNumber((*json)["size"].asNumber(0)));
            meta.path = (*json)["path"].asString((*json)["url"].asString());
            meta.checksum = (*json)["checksum"].asString((*json)["sha256"].asString());
            if (json->isObject()) {
                for (const auto& [k, v] : json->asObject()) meta.extra[k] = v.asString();
            }
            return meta;
        }
        meta.extra["parseError"] = jsonError;
    }

    if (text.find('&') != std::string::npos || text.find('=') != std::string::npos) {
        auto q = util::parseQueryLastValue(text);
        meta.filename = q.count("filename") ? q["filename"] : q["name"];
        meta.mimeType = q.count("mimeType") ? q["mimeType"] : (q.count("mime") ? q["mime"] : q["type"]);
        auto size = q.count("sizeBytes") ? util::parseInt64(q["sizeBytes"]) : util::parseInt64(q["size"]);
        meta.sizeBytes = size.value_or(0);
        meta.path = q.count("path") ? q["path"] : q["url"];
        meta.checksum = q.count("checksum") ? q["checksum"] : q["sha256"];
        meta.extra = q;
        return meta;
    }

    auto parts = util::split(text, '|', true);
    if (parts.size() >= 1) meta.filename = util::trim(parts[0]);
    if (parts.size() >= 2) meta.mimeType = util::trim(parts[1]);
    if (parts.size() >= 3) meta.sizeBytes = util::parseInt64(parts[2]).value_or(0);
    if (parts.size() >= 4) meta.path = util::trim(parts[3]);
    if (parts.size() >= 5) meta.checksum = util::trim(parts[4]);
    return meta;
}

UploadDecision UploadProcessor::process(std::string_view input, MediaKind expected) const {
    return process(parseMetadata(input), expected);
}

UploadDecision UploadProcessor::process(const MediaMetadata& metadata, MediaKind expected) const {
    UploadDecision decision;
    decision.metadata = metadata;
    decision.kind = validator_.classify(metadata);
    decision.validation = validator_.validate(metadata, expected);
    std::string base = util::safeId(util::basename(metadata.filename));
    std::string prefix = expected == MediaKind::Video ? "videos" : expected == MediaKind::Document ? "documents" : "images";
    if (decision.kind == MediaKind::Video) prefix = "videos";
    else if (decision.kind == MediaKind::Document) prefix = "documents";
    decision.normalizedStoragePath = "public/uploads/" + prefix + "/" + (base.empty() ? "unnamed" : base);
    return decision;
}

std::vector<UploadDecision> UploadProcessor::processBatch(std::string_view input, MediaKind expected) const {
    std::vector<UploadDecision> out;
    std::string text(input);
    for (const auto& line : util::split(text, '\n', false)) {
        std::string trimmed = util::trim(line);
        if (!trimmed.empty()) out.push_back(process(trimmed, expected));
    }
    if (out.empty() && !util::trim(input).empty()) out.push_back(process(input, expected));
    return out;
}

} // namespace sokomoja
