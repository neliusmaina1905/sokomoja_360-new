#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sokomoja {

enum class SettlementStatus {
    Draft,
    Ready,
    Held,
    Paid,
    Failed,
    Reversed
};

enum class PaymentChannel {
    Cash,
    Mpesa,
    BankTransfer,
    Wallet,
    ManualAdjustment
};

enum class LedgerType {
    GrossSale,
    MarketplaceFee,
    CountyLevy,
    PromotionCredit,
    RefundDebit,
    SellerPayout,
    RoundingAdjustment,
    HoldReserve,
    ReleaseReserve
};

struct Money {
    std::int64_t cents{0};
    std::string currency{"KES"};

    Money() = default;
    Money(std::int64_t value, std::string code);

    bool isNegative() const;
    bool isZero() const;
    Money abs() const;
    Money withCurrency(std::string code) const;
};

struct SettlementParty {
    std::string id;
    std::string displayName;
    std::string county;
    std::string category;
    bool verified{false};
    bool taxRegistered{false};
    bool payoutBlocked{false};
    int riskScore{0};
};

struct FeeRule {
    std::string county;
    std::string category;
    int basisPoints{0};
    std::int64_t flatCents{0};
    std::int64_t minimumFeeCents{0};
    std::int64_t maximumFeeCents{0};
    bool appliesToVerifiedSellers{true};
    bool appliesToUnverifiedSellers{true};
};

struct SettlementInput {
    std::string orderId;
    std::string listingId;
    SettlementParty seller;
    SettlementParty buyer;
    Money gross;
    Money discount;
    Money refund;
    PaymentChannel channel{PaymentChannel::Mpesa};
    int quantity{1};
    bool disputed{false};
    bool delivered{false};
    bool buyerConfirmed{false};
    bool manualHold{false};
    std::vector<std::string> tags;
};

struct LedgerEntry {
    std::string id;
    LedgerType type{LedgerType::GrossSale};
    Money amount;
    std::string account;
    std::string memo;
    bool debit{false};
    bool reversible{true};
};

struct SettlementStatement {
    std::string settlementId;
    std::string orderId;
    SettlementStatus status{SettlementStatus::Draft};
    Money gross;
    Money net;
    Money fees;
    Money levies;
    Money reserves;
    Money refunds;
    std::vector<LedgerEntry> entries;
    std::vector<std::string> warnings;
    std::vector<std::string> blockers;
};

struct ReconciliationIssue {
    std::string code;
    std::string field;
    std::string message;
    bool blocking{false};
};

class SettlementPolicy {
public:
    SettlementPolicy();

    void addRule(FeeRule rule);
    void setDefaultFeeBasisPoints(int bps);
    void setDefaultCountyLevyBasisPoints(int bps);
    void setReserveBasisPoints(int bps);
    void setMinimumPayoutCents(std::int64_t cents);
    void setHighRiskHoldThreshold(int score);

    int defaultFeeBasisPoints() const;
    int defaultCountyLevyBasisPoints() const;
    int reserveBasisPoints() const;
    std::int64_t minimumPayoutCents() const;
    int highRiskHoldThreshold() const;

    FeeRule selectRule(const SettlementInput& input) const;
    std::vector<FeeRule> rulesForCounty(std::string_view county) const;

private:
    std::vector<FeeRule> rules_;
    int defaultFeeBasisPoints_{350};
    int countyLevyBasisPoints_{50};
    int reserveBasisPoints_{200};
    std::int64_t minimumPayoutCents_{1000};
    int highRiskHoldThreshold_{75};
};

class LedgerBook {
public:
    void add(LedgerEntry entry);
    void reverseByAccount(std::string_view account, std::string reason);
    Money sum(LedgerType type, std::string currency = "KES") const;
    Money accountBalance(std::string_view account, std::string currency = "KES") const;
    std::vector<LedgerEntry> byType(LedgerType type) const;
    std::vector<LedgerEntry> byAccount(std::string_view account) const;
    const std::vector<LedgerEntry>& entries() const;

private:
    std::vector<LedgerEntry> entries_;
};

class SettlementEngine {
public:
    explicit SettlementEngine(SettlementPolicy policy = SettlementPolicy{});

    SettlementStatement buildStatement(const SettlementInput& input) const;
    std::vector<ReconciliationIssue> validateInput(const SettlementInput& input) const;
    SettlementStatus classifyStatus(const SettlementInput& input, const SettlementStatement& statement) const;
    Money calculateMarketplaceFee(const SettlementInput& input) const;
    Money calculateCountyLevy(const SettlementInput& input) const;
    Money calculateReserve(const SettlementInput& input) const;
    Money calculateNetPayout(const SettlementInput& input) const;
    std::string makeSettlementId(const SettlementInput& input) const;

private:
    SettlementPolicy policy_;

    void appendGrossSale(const SettlementInput& input, SettlementStatement& statement, LedgerBook& book) const;
    void appendFeeEntries(const SettlementInput& input, SettlementStatement& statement, LedgerBook& book) const;
    void appendRefundEntries(const SettlementInput& input, SettlementStatement& statement, LedgerBook& book) const;
    void appendReserveEntries(const SettlementInput& input, SettlementStatement& statement, LedgerBook& book) const;
    void appendPayoutEntry(const SettlementInput& input, SettlementStatement& statement, LedgerBook& book) const;
    void appendWarnings(const SettlementInput& input, SettlementStatement& statement) const;
};

std::string settlementStatusName(SettlementStatus status);
std::string paymentChannelName(PaymentChannel channel);
std::string ledgerTypeName(LedgerType type);
Money addMoney(const Money& a, const Money& b);
Money subtractMoney(const Money& a, const Money& b);
Money multiplyBasisPoints(const Money& base, int basisPoints);
Money clampMoney(const Money& value, std::int64_t minCents, std::int64_t maxCents);
std::optional<Money> parseMoney(std::string_view text, std::string currency = "KES");
std::string formatMoney(const Money& money);
bool sameCurrency(const Money& a, const Money& b);
std::vector<SettlementInput> groupSettlementInputsBySeller(const std::vector<SettlementInput>& inputs, std::string_view sellerId);
std::map<std::string, Money> summarizePayoutsBySeller(const std::vector<SettlementStatement>& statements);
std::map<std::string, int> countSettlementsByStatus(const std::vector<SettlementStatement>& statements);
std::vector<ReconciliationIssue> reconcileStatements(const std::vector<SettlementStatement>& statements);
std::string settlementStatementToText(const SettlementStatement& statement);

} // namespace sokomoja

