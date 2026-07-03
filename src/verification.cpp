#include "sokomoja/verification.hpp"
#include "sokomoja/util.hpp"
#include <set>

namespace sokomoja {

ValidationResult VerificationRequest::validate() const {
    ValidationResult r;
    static const std::set<std::string> accepted{"national_id", "passport", "business_permit", "kra_pin", "driving_license"};
    std::string doc = util::toLower(documentType);
    if (doc.empty()) r.error("verification.type.empty", "documentType", "document type is required");
    else if (!accepted.count(doc)) r.error("verification.type.unsupported", "documentType", "unsupported verification document type");
    if (front.filename.empty()) r.error("verification.front.empty", "front", "front document image is required");
    if ((doc == "national_id" || doc == "driving_license") && back.filename.empty()) r.error("verification.back.empty", "back", "back document image is required for two-sided document types");
    UploadProcessor processor;
    if (!front.filename.empty()) r.merge(processor.process(front, MediaKind::Document).validation);
    if (!back.filename.empty()) r.merge(processor.process(back, MediaKind::Document).validation);
    if (!taxPin.empty() && taxPin.size() < 6) r.warning("verification.tax_pin.short", "taxPin", "tax pin appears shorter than expected");
    return r;
}

VerificationRequest parseVerificationMetadata(std::string_view input) {
    VerificationRequest req;
    std::string text = util::trim(input);
    UploadProcessor processor;
    if (text.empty()) return req;
    std::string err;
    if (text.front() == '{') {
        if (auto json = tryParseJson(text, &err)) {
            req.sellerId = (*json)["sellerId"].asString((*json)["seller"].asString());
            req.documentType = util::toLower((*json)["documentType"].asString((*json)["type"].asString()));
            req.taxPin = (*json)["taxPin"].asString((*json)["kraPin"].asString());
            req.submittedAt = (*json)["submittedAt"].asString();
            if ((*json)["front"].isObject()) req.front = processor.parseMetadata(dumpJson((*json)["front"]));
            else req.front.filename = (*json)["front"].asString((*json)["frontFile"].asString());
            if ((*json)["back"].isObject()) req.back = processor.parseMetadata(dumpJson((*json)["back"]));
            else req.back.filename = (*json)["back"].asString((*json)["backFile"].asString());
            return req;
        }
    }
    auto q = util::parseQueryLastValue(text);
    req.sellerId = q["sellerId"];
    req.documentType = util::toLower(q.count("documentType") ? q["documentType"] : q["type"]);
    req.front.filename = q.count("front") ? q["front"] : q["frontFile"];
    req.back.filename = q.count("back") ? q["back"] : q["backFile"];
    req.front.mimeType = q.count("frontMime") ? q["frontMime"] : "image/" + util::extensionOf(req.front.filename);
    req.back.mimeType = q.count("backMime") ? q["backMime"] : "image/" + util::extensionOf(req.back.filename);
    req.front.sizeBytes = util::parseInt64(q["frontSize"]).value_or(0);
    req.back.sizeBytes = util::parseInt64(q["backSize"]).value_or(0);
    return req;
}

VerificationRequest makeVerificationRequest(std::string frontFile, std::string backFile, std::string documentType) {
    VerificationRequest req;
    req.documentType = std::move(documentType);
    req.front.filename = std::move(frontFile);
    req.front.mimeType = "image/" + util::extensionOf(req.front.filename);
    req.front.sizeBytes = 256 * 1024;
    req.back.filename = std::move(backFile);
    req.back.mimeType = "image/" + util::extensionOf(req.back.filename);
    req.back.sizeBytes = req.back.filename.empty() ? 0 : 256 * 1024;
    return req;
}

} // namespace sokomoja
