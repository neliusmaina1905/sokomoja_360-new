#include "sokomoja/upload_pipeline.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>
#include <sstream>

namespace sokomoja {

std::string uploadRiskName(UploadRisk risk) {
    switch (risk) {
        case UploadRisk::Low: return "low";
        case UploadRisk::Medium: return "medium";
        case UploadRisk::High: return "high";
        case UploadRisk::Quarantine: return "quarantine";
    }
    return "unknown";
}

UploadRisk combineUploadRisk(const ValidationResult& validation, MediaKind extensionKind, MediaKind mimeKind, std::int64_t sizeBytes) {
    if (validation.errorCount() > 1) return UploadRisk::Quarantine;
    if (extensionKind != MediaKind::Unknown && mimeKind != MediaKind::Unknown && extensionKind != mimeKind) return UploadRisk::High;
    if (validation.errorCount() == 1) return UploadRisk::High;
    if (validation.hasWarnings()) return UploadRisk::Medium;
    if (sizeBytes == 0 || sizeBytes > 25 * 1024 * 1024) return UploadRisk::Medium;
    return UploadRisk::Low;
}

JsonValue ReconciledUpload::toJson() const {
    JsonValue::object_type obj;
    obj["filename"] = JsonValue(decision.metadata.filename);
    obj["mimeType"] = JsonValue(decision.metadata.mimeType);
    obj["sizeBytes"] = JsonValue(static_cast<double>(decision.metadata.sizeBytes));
    obj["path"] = JsonValue(decision.metadata.path);
    obj["normalizedStoragePath"] = JsonValue(decision.normalizedStoragePath);
    obj["observedKind"] = JsonValue(mediaKindName(decision.kind));
    obj["extensionKind"] = JsonValue(mediaKindName(extensionKind));
    obj["mimeKind"] = JsonValue(mediaKindName(mimeKind));
    obj["risk"] = JsonValue(uploadRiskName(risk));
    obj["validation"] = JsonValue(decision.validation.summary());
    JsonValue::array_type stageArray;
    for (const auto& stage : stages) stageArray.emplace_back(stage);
    obj["stages"] = JsonValue(stageArray);
    JsonValue::array_type noteArray;
    for (const auto& note : notes) noteArray.emplace_back(note);
    obj["notes"] = JsonValue(noteArray);
    return JsonValue(obj);
}

JsonValue UploadBatchReport::toJson() const {
    JsonValue::array_type items;
    for (const auto& upload : uploads) items.emplace_back(upload.toJson());
    JsonValue::object_type kinds;
    for (const auto& [kind, count] : byKind) kinds[kind] = JsonValue(static_cast<double>(count));
    JsonValue::object_type risks;
    for (const auto& [risk, count] : byRisk) risks[risk] = JsonValue(static_cast<double>(count));
    JsonValue::object_type obj;
    obj["uploads"] = JsonValue(items);
    obj["byKind"] = JsonValue(kinds);
    obj["byRisk"] = JsonValue(risks);
    obj["validation"] = JsonValue(validation.summary());
    obj["accepted"] = JsonValue(static_cast<double>(uploads.size() - byRisk.at("quarantine")));
    return JsonValue(obj);
}

UploadPipeline::UploadPipeline(MediaPolicy policy)
    : policy_(std::move(policy)), validator_(policy_), processor_(validator_) {}

MediaKind UploadPipeline::kindFromExtension(const std::string& filename) const {
    std::string ext = util::extensionOf(filename);
    if (policy_.imageExtensions.count(ext)) return MediaKind::Image;
    if (policy_.videoExtensions.count(ext)) return MediaKind::Video;
    if (policy_.documentExtensions.count(ext)) return MediaKind::Document;
    return MediaKind::Unknown;
}

MediaKind UploadPipeline::kindFromMime(const std::string& mime) const {
    std::string m = util::toLower(util::trim(mime));
    if (util::startsWith(m, "image/")) return MediaKind::Image;
    if (util::startsWith(m, "video/")) return MediaKind::Video;
    if (m == "application/pdf" || m == "application/x-pdf") return MediaKind::Document;
    return MediaKind::Unknown;
}

std::string UploadPipeline::storageKeyFor(const MediaMetadata& metadata, MediaKind kind) const {
    std::string prefix = "misc";
    if (kind == MediaKind::Image) prefix = "images";
    else if (kind == MediaKind::Video) prefix = "videos";
    else if (kind == MediaKind::Document) prefix = "documents";
    std::string basename = util::safeId(util::basename(metadata.filename));
    if (basename.empty()) basename = "unnamed";
    std::string checksumPart = metadata.checksum.empty() ? "unchecked" : util::safeId(metadata.checksum.substr(0, std::min<std::size_t>(metadata.checksum.size(), 12)));
    return "public/uploads/" + prefix + "/" + checksumPart + "-" + basename;
}

ReconciledUpload UploadPipeline::processOne(std::string_view input, MediaKind expected) const {
    return processOne(processor_.parseMetadata(input), expected);
}

ReconciledUpload UploadPipeline::processOne(const MediaMetadata& metadata, MediaKind expected) const {
    ReconciledUpload out;
    out.stages.push_back("parse_metadata");
    out.decision = processor_.process(metadata, expected);
    out.stages.push_back("classify_by_validator");
    out.extensionKind = kindFromExtension(metadata.filename);
    out.mimeKind = kindFromMime(metadata.mimeType);
    out.stages.push_back("reconcile_extension_and_mime");
    if (out.extensionKind == MediaKind::Unknown) out.notes.push_back("extension did not identify a supported media class");
    if (out.mimeKind == MediaKind::Unknown) out.notes.push_back("mime did not identify a supported media class");
    if (out.extensionKind != MediaKind::Unknown && out.mimeKind != MediaKind::Unknown && out.extensionKind != out.mimeKind) {
        bool documentImage = expected == MediaKind::Document && out.extensionKind == MediaKind::Image && out.mimeKind == MediaKind::Image;
        if (!documentImage) out.notes.push_back("extension and MIME classify the upload differently");
    }
    out.decision.normalizedStoragePath = storageKeyFor(metadata, expected == MediaKind::Unknown ? out.decision.kind : expected);
    out.stages.push_back("normalize_storage_key");
    if (util::normalizePath(metadata.path).find("../") != std::string::npos) out.notes.push_back("path normalization encountered parent traversal components");
    if (metadata.extra.count("parseError")) out.notes.push_back("metadata parser retained a JSON parse error for migration review");
    out.risk = combineUploadRisk(out.decision.validation, out.extensionKind, out.mimeKind, metadata.sizeBytes);
    out.stages.push_back("assign_policy_risk");
    return out;
}

UploadBatchReport UploadPipeline::processBatch(std::string_view input, MediaKind expected) const {
    UploadBatchReport report;
    report.byRisk["low"] = 0;
    report.byRisk["medium"] = 0;
    report.byRisk["high"] = 0;
    report.byRisk["quarantine"] = 0;
    std::string text(input);
    bool parsedAsJson = false;
    std::string jsonError;
    if (!util::trim(text).empty() && (util::trim(text).front() == '[' || util::trim(text).front() == '{')) {
        if (auto parsed = tryParseJson(text, &jsonError)) {
            parsedAsJson = true;
            return processJsonBatch(*parsed, expected);
        }
        report.validation.warning("upload.batch.json_parse", "body", jsonError);
    }
    if (!parsedAsJson) {
        for (const auto& line : util::split(text, '\n', false)) {
            auto trimmed = util::trim(line);
            if (trimmed.empty()) continue;
            report.uploads.push_back(processOne(trimmed, expected));
        }
        if (report.uploads.empty() && !util::trim(text).empty()) report.uploads.push_back(processOne(text, expected));
    }
    for (const auto& upload : report.uploads) {
        report.byKind[mediaKindName(upload.decision.kind)]++;
        report.byRisk[uploadRiskName(upload.risk)]++;
        report.validation.merge(upload.decision.validation);
    }
    return report;
}

UploadBatchReport UploadPipeline::processJsonBatch(const JsonValue& value, MediaKind expected) const {
    UploadBatchReport report;
    report.byRisk["low"] = 0;
    report.byRisk["medium"] = 0;
    report.byRisk["high"] = 0;
    report.byRisk["quarantine"] = 0;
    auto consume = [&](const JsonValue& item) {
        MediaMetadata meta;
        if (item.isObject()) {
            meta.filename = item["filename"].asString(item["name"].asString());
            meta.mimeType = item["mimeType"].asString(item["mime"].asString(item["type"].asString()));
            meta.sizeBytes = static_cast<std::int64_t>(item["sizeBytes"].asNumber(item["size"].asNumber(0)));
            meta.path = item["path"].asString(item["url"].asString());
            meta.checksum = item["checksum"].asString(item["sha256"].asString());
            for (const auto& [k, v] : item.asObject()) meta.extra[k] = v.asString();
            report.uploads.push_back(processOne(meta, expected));
        } else if (item.isString()) {
            report.uploads.push_back(processOne(item.asString(), expected));
        } else {
            report.validation.warning("upload.batch.item_ignored", "uploads", "non-object upload entry ignored");
        }
    };
    if (value.isArray()) {
        for (const auto& item : value.asArray()) consume(item);
    } else if (value.isObject() && value["uploads"].isArray()) {
        for (const auto& item : value["uploads"].asArray()) consume(item);
    } else {
        consume(value);
    }
    for (const auto& upload : report.uploads) {
        report.byKind[mediaKindName(upload.decision.kind)]++;
        report.byRisk[uploadRiskName(upload.risk)]++;
        report.validation.merge(upload.decision.validation);
    }
    return report;
}

} // namespace sokomoja
