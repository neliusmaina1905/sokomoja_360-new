#include "sokomoja/settlement.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace sokomoja {
namespace {

std::string normalize(std::string_view value) {
    std::string out;
    out.reserve(value.size());
    for (char c : value) {
        if (c >= 'A' && c <= 'Z') {
            out.push_back(static_cast<char>(c - 'A' + 'a'));
        } else if (c == '_' || c == '-') {
            out.push_back(' ');
        } else {
            out.push_back(c);
        }
    }
    while (!out.empty() && out.front() == ' ') {
        out.erase(out.begin());
    }
    while (!out.empty() && out.back() == ' ') {
        out.pop_back();
    }
    return out;
}

bool matchesField(std::string_view ruleValue, std::string_view inputValue) {
    if (ruleValue.empty() || ruleValue == "*") {
        return true;
    }
    return normalize(ruleValue) == normalize(inputValue);
}

std::string nextEntryId(const SettlementInput& input, LedgerType type, std::size_t index) {
    std::ostringstream os;
    os << input.orderId << "-" << ledgerTypeName(type) << "-" << index;
    std::string id = os.str();
    std::replace(id.begin(), id.end(), ' ', '-');
    return id;
}

std::int64_t positiveOrZero(std::int64_t value) {
    return value < 0 ? 0 : value;
}

void appendIssue(std::vector<ReconciliationIssue>& issues,
                 std::string code,
                 std::string field,
                 std::string message,
                 bool blocking) {
    ReconciliationIssue issue;
    issue.code = std::move(code);
    issue.field = std::move(field);
    issue.message = std::move(message);
    issue.blocking = blocking;
    issues.push_back(std::move(issue));
}

} // namespace

Money::Money(std::int64_t value, std::string code) : cents(value), currency(std::move(code)) {}

bool Money::isNegative() const {
    return cents < 0;
}

bool Money::isZero() const {
    return cents == 0;
}

Money Money::abs() const {
    return Money{cents < 0 ? -cents : cents, currency};
}

Money Money::withCurrency(std::string code) const {
    return Money{cents, std::move(code)};
}

SettlementPolicy::SettlementPolicy() {
    addRule(FeeRule{"Nairobi", "*", 420, 0, 500, 0, true, true});
    addRule(FeeRule{"Baringo", "livestock", 280, 0, 200, 0, true, true});
    addRule(FeeRule{"Baringo", "maize", 250, 0, 100, 0, true, true});
    addRule(FeeRule{"Mombasa", "fish", 300, 0, 100, 0, true, true});
    addRule(FeeRule{"*", "machinery", 500, 2500, 1000, 200000, true, true});
}

void SettlementPolicy::addRule(FeeRule rule) {
    if (rule.basisPoints < 0) {
        rule.basisPoints = 0;
    }
    if (rule.flatCents < 0) {
        rule.flatCents = 0;
    }
    rules_.push_back(std::move(rule));
}

void SettlementPolicy::setDefaultFeeBasisPoints(int bps) {
    defaultFeeBasisPoints_ = std::max(0, bps);
}

void SettlementPolicy::setDefaultCountyLevyBasisPoints(int bps) {
    countyLevyBasisPoints_ = std::max(0, bps);
}

void SettlementPolicy::setReserveBasisPoints(int bps) {
    reserveBasisPoints_ = std::max(0, bps);
}

void SettlementPolicy::setMinimumPayoutCents(std::int64_t cents) {
    minimumPayoutCents_ = positiveOrZero(cents);
}

void SettlementPolicy::setHighRiskHoldThreshold(int score) {
    highRiskHoldThreshold_ = std::max(0, std::min(100, score));
}

int SettlementPolicy::defaultFeeBasisPoints() const {
    return defaultFeeBasisPoints_;
}

int SettlementPolicy::defaultCountyLevyBasisPoints() const {
    return countyLevyBasisPoints_;
}

int SettlementPolicy::reserveBasisPoints() const {
    return reserveBasisPoints_;
}

std::int64_t SettlementPolicy::minimumPayoutCents() const {
    return minimumPayoutCents_;
}

int SettlementPolicy::highRiskHoldThreshold() const {
    return highRiskHoldThreshold_;
}

FeeRule SettlementPolicy::selectRule(const SettlementInput& input) const {
    FeeRule fallback{"*", "*", defaultFeeBasisPoints_, 0, 0, 0, true, true};
    int bestScore = -1;
    FeeRule best = fallback;

    for (const auto& rule : rules_) {
        if (!matchesField(rule.county, input.seller.county)) {
            continue;
        }
        if (!matchesField(rule.category, input.seller.category)) {
            continue;
        }
        if (input.seller.verified && !rule.appliesToVerifiedSellers) {
            continue;
        }
        if (!input.seller.verified && !rule.appliesToUnverifiedSellers) {
            continue;
        }

        int score = 0;
        if (normalize(rule.county) == normalize(input.seller.county)) {
            score += 2;
        }
        if (normalize(rule.category) == normalize(input.seller.category)) {
            score += 2;
        }
        if (score > bestScore) {
            bestScore = score;
            best = rule;
        }
    }

    return best;
}

std::vector<FeeRule> SettlementPolicy::rulesForCounty(std::string_view county) const {
    std::vector<FeeRule> out;
    for (const auto& rule : rules_) {
        if (matchesField(rule.county, county)) {
            out.push_back(rule);
        }
    }
    return out;
}

void LedgerBook::add(LedgerEntry entry) {
    if (entry.id.empty()) {
        entry.id = "ledger-" + std::to_string(entries_.size() + 1);
    }
    entries_.push_back(std::move(entry));
}

void LedgerBook::reverseByAccount(std::string_view account, std::string reason) {
    std::vector<LedgerEntry> additions;
    for (const auto& entry : entries_) {
        if (entry.account == account && entry.reversible) {
            LedgerEntry reversal = entry;
            reversal.id = entry.id + "-reversal";
            reversal.amount.cents = -entry.amount.cents;
            reversal.debit = !entry.debit;
            reversal.memo = std::move(reason);
            reversal.reversible = false;
            additions.push_back(std::move(reversal));
        }
    }
    for (auto& entry : additions) {
        entries_.push_back(std::move(entry));
    }
}

Money LedgerBook::sum(LedgerType type, std::string currency) const {
    Money total{0, std::move(currency)};
    for (const auto& entry : entries_) {
        if (entry.type == type && entry.amount.currency == total.currency) {
            total.cents += entry.amount.cents;
        }
    }
    return total;
}

Money LedgerBook::accountBalance(std::string_view account, std::string currency) const {
    Money total{0, std::move(currency)};
    for (const auto& entry : entries_) {
        if (entry.account == account && entry.amount.currency == total.currency) {
            total.cents += entry.amount.cents;
        }
    }
    return total;
}

std::vector<LedgerEntry> LedgerBook::byType(LedgerType type) const {
    std::vector<LedgerEntry> out;
    for (const auto& entry : entries_) {
        if (entry.type == type) {
            out.push_back(entry);
        }
    }
    return out;
}

std::vector<LedgerEntry> LedgerBook::byAccount(std::string_view account) const {
    std::vector<LedgerEntry> out;
    for (const auto& entry : entries_) {
        if (entry.account == account) {
            out.push_back(entry);
        }
    }
    return out;
}

const std::vector<LedgerEntry>& LedgerBook::entries() const {
    return entries_;
}

SettlementEngine::SettlementEngine(SettlementPolicy policy) : policy_(std::move(policy)) {}

SettlementStatement SettlementEngine::buildStatement(const SettlementInput& input) const {
    SettlementStatement statement;
    statement.settlementId = makeSettlementId(input);
    statement.orderId = input.orderId;
    statement.gross = input.gross;
    statement.refunds = input.refund;

    LedgerBook book;
    appendGrossSale(input, statement, book);
    appendFeeEntries(input, statement, book);
    appendRefundEntries(input, statement, book);
    appendReserveEntries(input, statement, book);
    appendPayoutEntry(input, statement, book);
    appendWarnings(input, statement);

    statement.entries = book.entries();
    statement.fees = book.sum(LedgerType::MarketplaceFee, input.gross.currency);
    statement.levies = book.sum(LedgerType::CountyLevy, input.gross.currency);
    statement.reserves = book.sum(LedgerType::HoldReserve, input.gross.currency);
    statement.net = calculateNetPayout(input);
    statement.status = classifyStatus(input, statement);

    auto issues = validateInput(input);
    for (const auto& issue : issues) {
        if (issue.blocking) {
            statement.blockers.push_back(issue.code + ":" + issue.message);
        } else {
            statement.warnings.push_back(issue.code + ":" + issue.message);
        }
    }

    if (statement.status == SettlementStatus::Held && statement.blockers.empty()) {
        statement.blockers.push_back("settlement placed on hold");
    }

    return statement;
}

std::vector<ReconciliationIssue> SettlementEngine::validateInput(const SettlementInput& input) const {
    std::vector<ReconciliationIssue> issues;

    if (input.orderId.empty()) {
        appendIssue(issues, "missing_order", "orderId", "order id is required", true);
    }
    if (input.listingId.empty()) {
        appendIssue(issues, "missing_listing", "listingId", "listing id is required", true);
    }
    if (input.seller.id.empty()) {
        appendIssue(issues, "missing_seller", "seller.id", "seller id is required", true);
    }
    if (input.buyer.id.empty()) {
        appendIssue(issues, "missing_buyer", "buyer.id", "buyer id is required", true);
    }
    if (input.quantity <= 0) {
        appendIssue(issues, "invalid_quantity", "quantity", "quantity must be positive", true);
    }
    if (input.gross.cents <= 0) {
        appendIssue(issues, "invalid_gross", "gross", "gross amount must be positive", true);
    }
    if (input.discount.cents < 0) {
        appendIssue(issues, "invalid_discount", "discount", "discount cannot be negative", true);
    }
    if (input.refund.cents < 0) {
        appendIssue(issues, "invalid_refund", "refund", "refund cannot be negative", true);
    }
    if (!sameCurrency(input.gross, input.discount) || !sameCurrency(input.gross, input.refund)) {
        appendIssue(issues, "currency_mismatch", "currency", "settlement money fields must use same currency", true);
    }
    if (input.discount.cents > input.gross.cents) {
        appendIssue(issues, "discount_exceeds_gross", "discount", "discount exceeds gross sale", true);
    }
    if (input.refund.cents > input.gross.cents) {
        appendIssue(issues, "refund_exceeds_gross", "refund", "refund exceeds gross sale", true);
    }
    if (input.disputed && input.buyerConfirmed) {
        appendIssue(issues, "disputed_confirmed", "status", "disputed order cannot be buyer-confirmed", false);
    }
    if (!input.seller.verified) {
        appendIssue(issues, "seller_unverified", "seller.verified", "unverified seller may require hold", false);
    }
    if (input.seller.payoutBlocked) {
        appendIssue(issues, "payout_blocked", "seller.payoutBlocked", "seller payout is blocked", true);
    }
    if (input.seller.riskScore >= policy_.highRiskHoldThreshold()) {
        appendIssue(issues, "seller_high_risk", "seller.riskScore", "seller risk score exceeds policy threshold", false);
    }

    return issues;
}

SettlementStatus SettlementEngine::classifyStatus(const SettlementInput& input, const SettlementStatement& statement) const {
    if (!statement.blockers.empty()) {
        return SettlementStatus::Held;
    }
    if (input.disputed || input.manualHold || input.seller.riskScore >= policy_.highRiskHoldThreshold()) {
        return SettlementStatus::Held;
    }
    if (input.refund.cents > 0 && input.refund.cents >= input.gross.cents) {
        return SettlementStatus::Reversed;
    }
    if (!input.delivered || !input.buyerConfirmed) {
        return SettlementStatus::Ready;
    }
    if (statement.net.cents < policy_.minimumPayoutCents()) {
        return SettlementStatus::Ready;
    }
    return SettlementStatus::Paid;
}

Money SettlementEngine::calculateMarketplaceFee(const SettlementInput& input) const {
    FeeRule rule = policy_.selectRule(input);
    Money fee = multiplyBasisPoints(input.gross, rule.basisPoints);
    fee.cents += rule.flatCents;

    if (rule.minimumFeeCents > 0 && fee.cents < rule.minimumFeeCents) {
        fee.cents = rule.minimumFeeCents;
    }
    if (rule.maximumFeeCents > 0 && fee.cents > rule.maximumFeeCents) {
        fee.cents = rule.maximumFeeCents;
    }
    if (fee.cents > input.gross.cents) {
        fee.cents = input.gross.cents;
    }
    return fee;
}

Money SettlementEngine::calculateCountyLevy(const SettlementInput& input) const {
    if (normalize(input.seller.county).empty()) {
        return Money{0, input.gross.currency};
    }
    Money levy = multiplyBasisPoints(input.gross, policy_.defaultCountyLevyBasisPoints());
    if (input.seller.taxRegistered) {
        levy.cents = levy.cents / 2;
    }
    return levy;
}

Money SettlementEngine::calculateReserve(const SettlementInput& input) const {
    if (input.seller.verified && input.seller.riskScore < 50 && !input.disputed) {
        return Money{0, input.gross.currency};
    }
    Money reserve = multiplyBasisPoints(input.gross, policy_.reserveBasisPoints());
    if (input.disputed) {
        reserve.cents += multiplyBasisPoints(input.gross, 500).cents;
    }
    if (!input.seller.verified) {
        reserve.cents += multiplyBasisPoints(input.gross, 250).cents;
    }
    return reserve;
}

Money SettlementEngine::calculateNetPayout(const SettlementInput& input) const {
    Money fee = calculateMarketplaceFee(input);
    Money levy = calculateCountyLevy(input);
    Money reserve = calculateReserve(input);
    Money net = input.gross;
    net.cents -= input.discount.cents;
    net.cents -= input.refund.cents;
    net.cents -= fee.cents;
    net.cents -= levy.cents;
    net.cents -= reserve.cents;
    if (net.cents < 0) {
        net.cents = 0;
    }
    return net;
}

std::string SettlementEngine::makeSettlementId(const SettlementInput& input) const {
    std::string id = "stl";
    id += "-";
    id += input.orderId.empty() ? "missing-order" : input.orderId;
    id += "-";
    id += input.seller.id.empty() ? "missing-seller" : input.seller.id;
    return id;
}

void SettlementEngine::appendGrossSale(const SettlementInput& input, SettlementStatement&, LedgerBook& book) const {
    LedgerEntry entry;
    entry.id = nextEntryId(input, LedgerType::GrossSale, book.entries().size());
    entry.type = LedgerType::GrossSale;
    entry.amount = input.gross;
    entry.account = "gross-sales";
    entry.memo = "gross sale for listing " + input.listingId;
    entry.debit = false;
    book.add(std::move(entry));
}

void SettlementEngine::appendFeeEntries(const SettlementInput& input, SettlementStatement&, LedgerBook& book) const {
    Money fee = calculateMarketplaceFee(input);
    if (!fee.isZero()) {
        LedgerEntry entry;
        entry.id = nextEntryId(input, LedgerType::MarketplaceFee, book.entries().size());
        entry.type = LedgerType::MarketplaceFee;
        entry.amount = Money{-fee.cents, fee.currency};
        entry.account = "marketplace-fees";
        entry.memo = "marketplace fee";
        entry.debit = true;
        book.add(std::move(entry));
    }

    Money levy = calculateCountyLevy(input);
    if (!levy.isZero()) {
        LedgerEntry entry;
        entry.id = nextEntryId(input, LedgerType::CountyLevy, book.entries().size());
        entry.type = LedgerType::CountyLevy;
        entry.amount = Money{-levy.cents, levy.currency};
        entry.account = "county-levies";
        entry.memo = "county levy for " + input.seller.county;
        entry.debit = true;
        book.add(std::move(entry));
    }
}

void SettlementEngine::appendRefundEntries(const SettlementInput& input, SettlementStatement&, LedgerBook& book) const {
    if (input.refund.cents > 0) {
        LedgerEntry entry;
        entry.id = nextEntryId(input, LedgerType::RefundDebit, book.entries().size());
        entry.type = LedgerType::RefundDebit;
        entry.amount = Money{-input.refund.cents, input.refund.currency};
        entry.account = "refunds";
        entry.memo = "buyer refund";
        entry.debit = true;
        book.add(std::move(entry));
    }

    if (input.discount.cents > 0) {
        LedgerEntry entry;
        entry.id = nextEntryId(input, LedgerType::PromotionCredit, book.entries().size());
        entry.type = LedgerType::PromotionCredit;
        entry.amount = Money{-input.discount.cents, input.discount.currency};
        entry.account = "promotions";
        entry.memo = "seller or campaign discount";
        entry.debit = true;
        book.add(std::move(entry));
    }
}

void SettlementEngine::appendReserveEntries(const SettlementInput& input, SettlementStatement&, LedgerBook& book) const {
    Money reserve = calculateReserve(input);
    if (!reserve.isZero()) {
        LedgerEntry entry;
        entry.id = nextEntryId(input, LedgerType::HoldReserve, book.entries().size());
        entry.type = LedgerType::HoldReserve;
        entry.amount = Money{-reserve.cents, reserve.currency};
        entry.account = "risk-reserve";
        entry.memo = "risk reserve hold";
        entry.debit = true;
        book.add(std::move(entry));
    }
}

void SettlementEngine::appendPayoutEntry(const SettlementInput& input, SettlementStatement&, LedgerBook& book) const {
    Money net = calculateNetPayout(input);
    if (net.cents > 0) {
        LedgerEntry entry;
        entry.id = nextEntryId(input, LedgerType::SellerPayout, book.entries().size());
        entry.type = LedgerType::SellerPayout;
        entry.amount = Money{-net.cents, net.currency};
        entry.account = "seller:" + input.seller.id;
        entry.memo = "seller payout";
        entry.debit = true;
        book.add(std::move(entry));
    }
}

void SettlementEngine::appendWarnings(const SettlementInput& input, SettlementStatement& statement) const {
    if (!input.delivered) {
        statement.warnings.push_back("delivery not confirmed");
    }
    if (!input.buyerConfirmed) {
        statement.warnings.push_back("buyer confirmation missing");
    }
    if (input.channel == PaymentChannel::Cash) {
        statement.warnings.push_back("cash settlement requires manual reconciliation");
    }
    if (input.tags.empty()) {
        statement.warnings.push_back("order has no classification tags");
    }
}

std::string settlementStatusName(SettlementStatus status) {
    switch (status) {
        case SettlementStatus::Draft: return "draft";
        case SettlementStatus::Ready: return "ready";
        case SettlementStatus::Held: return "held";
        case SettlementStatus::Paid: return "paid";
        case SettlementStatus::Failed: return "failed";
        case SettlementStatus::Reversed: return "reversed";
    }
    return "unknown";
}

std::string paymentChannelName(PaymentChannel channel) {
    switch (channel) {
        case PaymentChannel::Cash: return "cash";
        case PaymentChannel::Mpesa: return "mpesa";
        case PaymentChannel::BankTransfer: return "bank_transfer";
        case PaymentChannel::Wallet: return "wallet";
        case PaymentChannel::ManualAdjustment: return "manual_adjustment";
    }
    return "unknown";
}

std::string ledgerTypeName(LedgerType type) {
    switch (type) {
        case LedgerType::GrossSale: return "gross_sale";
        case LedgerType::MarketplaceFee: return "marketplace_fee";
        case LedgerType::CountyLevy: return "county_levy";
        case LedgerType::PromotionCredit: return "promotion_credit";
        case LedgerType::RefundDebit: return "refund_debit";
        case LedgerType::SellerPayout: return "seller_payout";
        case LedgerType::RoundingAdjustment: return "rounding_adjustment";
        case LedgerType::HoldReserve: return "hold_reserve";
        case LedgerType::ReleaseReserve: return "release_reserve";
    }
    return "unknown";
}

bool sameCurrency(const Money& a, const Money& b) {
    return a.currency == b.currency;
}

Money addMoney(const Money& a, const Money& b) {
    if (!sameCurrency(a, b)) {
        return a;
    }
    return Money{a.cents + b.cents, a.currency};
}

Money subtractMoney(const Money& a, const Money& b) {
    if (!sameCurrency(a, b)) {
        return a;
    }
    return Money{a.cents - b.cents, a.currency};
}

Money multiplyBasisPoints(const Money& base, int basisPoints) {
    std::int64_t value = (base.cents * static_cast<std::int64_t>(basisPoints) + 5000) / 10000;
    return Money{value, base.currency};
}

Money clampMoney(const Money& value, std::int64_t minCents, std::int64_t maxCents) {
    Money out = value;
    if (out.cents < minCents) {
        out.cents = minCents;
    }
    if (maxCents > 0 && out.cents > maxCents) {
        out.cents = maxCents;
    }
    return out;
}

std::optional<Money> parseMoney(std::string_view text, std::string currency) {
    std::string s(text);
    s.erase(std::remove(s.begin(), s.end(), ','), s.end());
    if (s.empty()) {
        return std::nullopt;
    }

    bool negative = false;
    if (s.front() == '-') {
        negative = true;
        s.erase(s.begin());
    }

    std::string whole;
    std::string fraction;
    bool afterDot = false;
    for (char c : s) {
        if (c == '.') {
            if (afterDot) {
                return std::nullopt;
            }
            afterDot = true;
            continue;
        }
        if (c < '0' || c > '9') {
            return std::nullopt;
        }
        if (afterDot) {
            fraction.push_back(c);
        } else {
            whole.push_back(c);
        }
    }

    if (whole.empty()) {
        whole = "0";
    }
    if (fraction.size() > 2) {
        fraction.resize(2);
    }
    while (fraction.size() < 2) {
        fraction.push_back('0');
    }

    std::int64_t cents = std::stoll(whole) * 100 + std::stoll(fraction);
    if (negative) {
        cents = -cents;
    }
    return Money{cents, std::move(currency)};
}

std::string formatMoney(const Money& money) {
    std::ostringstream os;
    std::int64_t absValue = money.cents < 0 ? -money.cents : money.cents;
    if (money.cents < 0) {
        os << "-";
    }
    os << money.currency << " " << (absValue / 100) << ".";
    os << std::setw(2) << std::setfill('0') << (absValue % 100);
    return os.str();
}

std::vector<SettlementInput> groupSettlementInputsBySeller(const std::vector<SettlementInput>& inputs, std::string_view sellerId) {
    std::vector<SettlementInput> out;
    for (const auto& input : inputs) {
        if (input.seller.id == sellerId) {
            out.push_back(input);
        }
    }
    return out;
}

std::map<std::string, Money> summarizePayoutsBySeller(const std::vector<SettlementStatement>& statements) {
    std::map<std::string, Money> out;
    for (const auto& statement : statements) {
        for (const auto& entry : statement.entries) {
            if (entry.type == LedgerType::SellerPayout && entry.account.rfind("seller:", 0) == 0) {
                std::string sellerId = entry.account.substr(7);
                auto it = out.find(sellerId);
                if (it == out.end()) {
                    out.emplace(sellerId, Money{-entry.amount.cents, entry.amount.currency});
                } else if (it->second.currency == entry.amount.currency) {
                    it->second.cents += -entry.amount.cents;
                }
            }
        }
    }
    return out;
}

std::map<std::string, int> countSettlementsByStatus(const std::vector<SettlementStatement>& statements) {
    std::map<std::string, int> out;
    for (const auto& statement : statements) {
        out[settlementStatusName(statement.status)] += 1;
    }
    return out;
}

std::vector<ReconciliationIssue> reconcileStatements(const std::vector<SettlementStatement>& statements) {
    std::vector<ReconciliationIssue> issues;
    std::set<std::string> ids;
    for (const auto& statement : statements) {
        if (statement.settlementId.empty()) {
            appendIssue(issues, "missing_settlement_id", "settlementId", "settlement id is empty", true);
        } else if (!ids.insert(statement.settlementId).second) {
            appendIssue(issues, "duplicate_settlement_id", "settlementId", statement.settlementId, true);
        }

        Money grossSum{0, statement.gross.currency};
        for (const auto& entry : statement.entries) {
            if (entry.type == LedgerType::GrossSale) {
                grossSum.cents += entry.amount.cents;
            }
        }
        if (grossSum.cents != statement.gross.cents) {
            appendIssue(issues, "gross_mismatch", "entries", "ledger gross does not match statement gross", true);
        }

        if (statement.status == SettlementStatus::Paid && !statement.blockers.empty()) {
            appendIssue(issues, "paid_with_blockers", "status", "paid settlement still has blockers", true);
        }
    }
    return issues;
}

std::string settlementStatementToText(const SettlementStatement& statement) {
    std::ostringstream os;
    os << "settlement=" << statement.settlementId << "\n";
    os << "order=" << statement.orderId << "\n";
    os << "status=" << settlementStatusName(statement.status) << "\n";
    os << "gross=" << formatMoney(statement.gross) << "\n";
    os << "net=" << formatMoney(statement.net) << "\n";
    os << "fees=" << formatMoney(statement.fees) << "\n";
    os << "levies=" << formatMoney(statement.levies) << "\n";
    os << "reserves=" << formatMoney(statement.reserves) << "\n";
    os << "entries=" << statement.entries.size() << "\n";
    for (const auto& entry : statement.entries) {
        os << entry.id << "|" << ledgerTypeName(entry.type) << "|" << entry.account << "|" << formatMoney(entry.amount) << "\n";
    }
    for (const auto& warning : statement.warnings) {
        os << "warning=" << warning << "\n";
    }
    for (const auto& blocker : statement.blockers) {
        os << "blocker=" << blocker << "\n";
    }
    return os.str();
}

} // namespace sokomoja

