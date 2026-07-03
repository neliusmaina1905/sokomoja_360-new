#include "sokomoja/pricing.hpp"

#include <algorithm>
#include <cctype>
#include <limits>

namespace sokomoja {
namespace {

std::string lowerCopy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool blank(const std::string& value) {
    return value.find_first_not_of(" \t\r\n") == std::string::npos;
}

long long clampMoney(long long value) {
    if (value < 0) {
        return 0;
    }
    if (value > 99999999999LL) {
        return 99999999999LL;
    }
    return value;
}

PricingAdjustment adjustment(std::string code, std::string description, long long amount) {
    PricingAdjustment item;
    item.code = std::move(code);
    item.description = std::move(description);
    item.amountCents = amount;
    return item;
}

long long percentOf(long long value, int basisPoints) {
    return (value * basisPoints + 5000) / 10000;
}

} // namespace

std::vector<std::string> validatePricingInput(const PricingInput& input) {
    std::vector<std::string> issues;
    if (blank(input.category)) {
        issues.push_back("category is required");
    }
    if (blank(input.county)) {
        issues.push_back("county is required");
    }
    if (input.quantity <= 0) {
        issues.push_back("quantity must be positive");
    }
    if (input.quantity > 100000) {
        issues.push_back("quantity exceeds quotation limit");
    }
    if (input.unitPriceCents <= 0) {
        issues.push_back("unit price must be positive");
    }
    if (input.unitPriceCents > 100000000LL) {
        issues.push_back("unit price exceeds quotation limit");
    }
    return issues;
}

long long calculateMarketplaceFee(long long subtotalCents, const std::string& sellerTier) {
    const auto tier = lowerCopy(sellerTier);
    int basisPoints = 250;
    if (tier == "starter") {
        basisPoints = 300;
    } else if (tier == "verified") {
        basisPoints = 225;
    } else if (tier == "premium") {
        basisPoints = 175;
    } else if (tier == "cooperative") {
        basisPoints = 125;
    }
    return clampMoney(percentOf(subtotalCents, basisPoints));
}

long long calculateCountyFee(long long subtotalCents, const std::string& county) {
    const auto normalized = lowerCopy(county);
    int basisPoints = 35;
    if (normalized == "nairobi") {
        basisPoints = 60;
    } else if (normalized == "mombasa") {
        basisPoints = 55;
    } else if (normalized == "baringo") {
        basisPoints = 25;
    } else if (normalized == "lamu") {
        basisPoints = 20;
    } else if (normalized == "nakuru") {
        basisPoints = 45;
    }
    return clampMoney(percentOf(subtotalCents, basisPoints));
}

long long calculateBulkDiscount(long long subtotalCents, int quantity) {
    if (quantity >= 1000) {
        return percentOf(subtotalCents, 700);
    }
    if (quantity >= 500) {
        return percentOf(subtotalCents, 500);
    }
    if (quantity >= 100) {
        return percentOf(subtotalCents, 300);
    }
    if (quantity >= 50) {
        return percentOf(subtotalCents, 150);
    }
    return 0;
}

long long calculateCouponDiscount(long long subtotalCents, const std::string& couponCode, bool buyerIsVerified) {
    const auto code = lowerCopy(couponCode);
    if (code.empty()) {
        return 0;
    }
    if (code == "firstmarket") {
        return std::min(percentOf(subtotalCents, 400), 100000LL);
    }
    if (code == "verifiedbuyer" && buyerIsVerified) {
        return std::min(percentOf(subtotalCents, 250), 75000LL);
    }
    if (code == "countyfair") {
        return std::min(percentOf(subtotalCents, 150), 50000LL);
    }
    return 0;
}

long long calculateTax(long long taxableCents) {
    return clampMoney(percentOf(std::max<long long>(0, taxableCents), 1600));
}

PricingBreakdown quotePrice(const PricingInput& input) {
    PricingBreakdown out;
    out.issues = validatePricingInput(input);
    if (!out.issues.empty()) {
        return out;
    }

    out.subtotalCents = clampMoney(static_cast<long long>(input.quantity) * input.unitPriceCents);
    out.marketplaceFeeCents = calculateMarketplaceFee(out.subtotalCents, input.sellerTier);
    out.countyFeeCents = calculateCountyFee(out.subtotalCents, input.county);

    const long long bulk = calculateBulkDiscount(out.subtotalCents, input.quantity);
    const long long coupon = calculateCouponDiscount(out.subtotalCents, input.couponCode, input.buyerIsVerified);
    const long long promotion = input.sellerPromotionActive ? percentOf(out.subtotalCents, 200) : 0;
    out.discountCents = std::min(out.subtotalCents, bulk + coupon + promotion);

    if (bulk > 0) {
        out.adjustments.push_back(adjustment("bulk_discount", "bulk quantity discount", -bulk));
    }
    if (coupon > 0) {
        out.adjustments.push_back(adjustment("coupon", "validated buyer coupon", -coupon));
    }
    if (promotion > 0) {
        out.adjustments.push_back(adjustment("seller_promotion", "seller promotion discount", -promotion));
    }
    out.adjustments.push_back(adjustment("marketplace_fee", "platform marketplace fee", out.marketplaceFeeCents));
    out.adjustments.push_back(adjustment("county_fee", "county logistics fee", out.countyFeeCents));

    const long long taxable = out.subtotalCents + out.marketplaceFeeCents + out.countyFeeCents - out.discountCents;
    out.taxCents = calculateTax(taxable);
    out.totalCents = clampMoney(taxable + out.taxCents);
    return out;
}

PriceBandSummary summarizePriceBands(const std::vector<PricingBreakdown>& quotes, const std::vector<PricingInput>& inputs) {
    PriceBandSummary summary;
    long long total = 0;
    summary.minTotalCents = std::numeric_limits<long long>::max();

    for (std::size_t i = 0; i < quotes.size(); ++i) {
        const auto& quote = quotes[i];
        if (!quote.issues.empty()) {
            continue;
        }
        summary.quotes += 1;
        summary.minTotalCents = std::min(summary.minTotalCents, quote.totalCents);
        summary.maxTotalCents = std::max(summary.maxTotalCents, quote.totalCents);
        total += quote.totalCents;
        if (i < inputs.size()) {
            summary.quotesByCounty[inputs[i].county] += 1;
            summary.revenueByCategory[inputs[i].category] += quote.totalCents;
        }
    }

    if (summary.quotes == 0) {
        summary.minTotalCents = 0;
        summary.averageTotalCents = 0;
    } else {
        summary.averageTotalCents = total / summary.quotes;
    }
    return summary;
}

} // namespace sokomoja

