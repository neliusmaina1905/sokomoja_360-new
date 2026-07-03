#include "sokomoja/route_table.hpp"
#include "sokomoja/util.hpp"
#include <algorithm>

namespace sokomoja {
namespace {
std::vector<std::string> segments(std::string_view path) {
    std::string p(path);
    if (!p.empty() && p.front() == '/') p.erase(p.begin());
    if (!p.empty() && p.back() == '/') p.pop_back();
    return util::split(p, '/', false);
}

bool dynamicSegment(const std::string& seg) {
    return (seg.size() > 2 && seg.front() == '{' && seg.back() == '}') || (seg.size() > 2 && seg.front() == '[' && seg.back() == ']');
}

std::string paramName(const std::string& seg) {
    if (dynamicSegment(seg)) return seg.substr(1, seg.size() - 2);
    return {};
}

std::optional<RouteMatch> matchEntry(const RouteEntry& entry, const Request& request) {
    if (entry.method != "*" && util::toLower(entry.method) != util::toLower(request.method)) return std::nullopt;
    auto patternSegs = segments(entry.pattern);
    auto pathSegs = segments(request.path);
    if (patternSegs.size() != pathSegs.size()) return std::nullopt;
    RouteMatch match;
    match.name = entry.name;
    match.handler = entry.handler;
    match.priority = 0;
    for (std::size_t i = 0; i < patternSegs.size(); ++i) {
        const auto& p = patternSegs[i];
        const auto& actual = pathSegs[i];
        if (dynamicSegment(p)) {
            if (actual.empty()) return std::nullopt;
            match.params[paramName(p)] = util::urlDecode(actual);
            match.priority += 3;
        } else if (p == actual) {
            match.priority += 20;
        } else {
            return std::nullopt;
        }
    }
    match.priority += static_cast<int>(patternSegs.size());
    return match;
}
}

void RouteTable::add(std::string method, std::string pattern, std::string name, RouteHandler handler) {
    entries_.push_back({std::move(method), std::move(pattern), std::move(name), std::move(handler), entries_.size()});
}

std::optional<RouteMatch> RouteTable::resolve(const Request& request) const {
    std::optional<RouteMatch> best;
    std::size_t bestOrder = 0;
    for (const auto& entry : entries_) {
        auto candidate = matchEntry(entry, request);
        if (!candidate) continue;
        if (!best || candidate->priority > best->priority || (candidate->priority == best->priority && entry.order < bestOrder)) {
            best = candidate;
            bestOrder = entry.order;
        }
    }
    return best;
}

std::vector<std::string> RouteTable::routeNames() const {
    std::vector<std::string> names;
    for (const auto& e : entries_) names.push_back(e.name);
    return names;
}

} // namespace sokomoja
