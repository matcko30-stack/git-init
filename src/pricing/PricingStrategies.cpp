#include "eventmgr/pricing/PricingStrategies.h"

#include "eventmgr/common/DateUtils.h"
#include "eventmgr/common/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>

namespace eventmgr {

namespace {
// Округлення до копійок
double roundMoney(double value) { return std::round(value * 100.0) / 100.0; }

void validateContext(const PricingContext& context) {
    if (context.basePrice < 0.0) {
        throw ValidationException("базова вартість участі не може бути від'ємною");
    }
}
} // namespace

// ------------------------------------------------------------------ Base
double BasePricingStrategy::calculate(const PricingContext& context) const {
    validateContext(context);
    return roundMoney(context.basePrice);
}
std::string BasePricingStrategy::name() const { return "Базова"; }
std::string BasePricingStrategy::description() const { return "фіксований тариф події"; }

// ------------------------------------------------------------------ Category
double CategoryPricingStrategy::multiplierFor(ParticipantCategory category) {
    switch (category) {
    case ParticipantCategory::Student: return 0.5;
    case ParticipantCategory::Guest: return 0.0;
    case ParticipantCategory::Regular: break;
    }
    return 1.0;
}

double CategoryPricingStrategy::calculate(const PricingContext& context) const {
    validateContext(context);
    return roundMoney(context.basePrice * multiplierFor(context.category));
}
std::string CategoryPricingStrategy::name() const { return "Категорійна"; }
std::string CategoryPricingStrategy::description() const {
    return "студент −50%, звичайний 100%, гість безкоштовно";
}

// ------------------------------------------------------------------ Dynamic
DynamicPricingStrategy::DynamicPricingStrategy()
    : DynamicPricingStrategy({{30, 0.75, "рання реєстрація (−25%)"},
                              {14, 0.90, "завчасна реєстрація (−10%)"},
                              {3, 1.00, "звичайний тариф"},
                              {std::numeric_limits<int>::min(), 1.20, "остання хвилина (+20%)"}}) {}

DynamicPricingStrategy::DynamicPricingStrategy(std::vector<Rule> rules) : rules_(std::move(rules)) {
    if (rules_.empty()) {
        throw ValidationException("динамічна стратегія потребує хоча б одного правила");
    }
    std::ranges::sort(rules_, std::ranges::greater{}, &Rule::minDaysBefore);
}

const DynamicPricingStrategy::Rule& DynamicPricingStrategy::ruleFor(int daysBefore) const {
    // Перше правило (від найбільшої межі), під яке підпадає кількість днів
    auto it = std::ranges::find_if(rules_, [daysBefore](const Rule& r) { return daysBefore >= r.minDaysBefore; });
    return it != rules_.end() ? *it : rules_.back();
}

double DynamicPricingStrategy::calculate(const PricingContext& context) const {
    validateContext(context);
    const int daysBefore = date::daysBetween(context.registrationDate, context.eventDate);
    return roundMoney(context.basePrice * ruleFor(daysBefore).multiplier);
}
std::string DynamicPricingStrategy::name() const { return "Динамічна"; }
std::string DynamicPricingStrategy::description() const {
    return "≥30 днів −25%, 14–29 −10%, 3–13 базова, 0–2 +20%";
}

// ------------------------------------------------------------------ Factory
std::unique_ptr<IPricingStrategy> makePricingStrategy(PricingKind kind) {
    switch (kind) {
    case PricingKind::Category: return std::make_unique<CategoryPricingStrategy>();
    case PricingKind::Dynamic: return std::make_unique<DynamicPricingStrategy>();
    case PricingKind::Base: break;
    }
    return std::make_unique<BasePricingStrategy>();
}

// ------------------------------------------------------------------ Context
PricingCalculator::PricingCalculator() : strategy_(std::make_unique<BasePricingStrategy>()) {}

PricingCalculator::PricingCalculator(std::unique_ptr<IPricingStrategy> strategy) {
    setStrategy(std::move(strategy));
}

void PricingCalculator::setStrategy(std::unique_ptr<IPricingStrategy> strategy) {
    if (!strategy) {
        throw ValidationException("стратегія ціноутворення не задана");
    }
    strategy_ = std::move(strategy);
}

double PricingCalculator::calculate(const PricingContext& context) const {
    return strategy_->calculate(context);
}

} // namespace eventmgr
