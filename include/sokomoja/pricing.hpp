#pragma once

#include <map>
#include <string>
#include <vector>

namespace sokomoja {

struct PricingInput {
    std::string category;
    std::string county;
    std::string sellerTier;
    std::string couponCode;
    int quantity = 0;
    long long unitPriceCents = 0;
    bool buyerIsVerified = false;
    bool sellerPromotionActive = false;
};

struct PricingAdjustment {
    std::string code;
    std::string description;
    long long amountCents = 0;
};

struct PricingBreakdown {
    long long subtotalCents = 0;
    long long marketplaceFeeCents = 0;
    long long countyFeeCents = 0;
    long long discountCents = 0;
    long long taxCents = 0;
    long long totalCents = 0;
    std::vector<PricingAdjustment> adjustments;
    std::vector<std::string> issues;
};

struct PriceBandSummary {
    int quotes = 0;
    long long minTotalCents = 0;
    long long maxTotalCents = 0;
    long long averageTotalCents = 0;
    std::map<std::string, int> quotesByCounty;
    std::map<std::string, long long> revenueByCategory;
};

PricingBreakdown quotePrice(const PricingInput& input);
long long calculateMarketplaceFee(long long subtotalCents, const std::string& sellerTier);
long long calculateCountyFee(long long subtotalCents, const std::string& county);
long long calculateBulkDiscount(long long subtotalCents, int quantity);
long long calculateCouponDiscount(long long subtotalCents, const std::string& couponCode, bool buyerIsVerified);
long long calculateTax(long long taxableCents);
std::vector<std::string> validatePricingInput(const PricingInput& input);
PriceBandSummary summarizePriceBands(const std::vector<PricingBreakdown>& quotes, const std::vector<PricingInput>& inputs);

} // namespace sokomoja

