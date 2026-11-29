#pragma once
// Патерн Strategy: розрахунок вартості участі в події.
//
// Усі стратегії мають спільний інтерфейс IPricingStrategy, однаковий набір
// вхідних параметрів (PricingContext) і повертають вартість у гривнях (double).
// Контекст PricingCalculator дозволяє замінити стратегію під час виконання
// програми без зміни власного коду.

#include "eventmgr/model/Enums.h"

#include <chrono>
#include <memory>
#include <string>
#include <vector>

namespace eventmgr {

// Однаковий для всіх стратегій набір вхідних даних
struct PricingContext {
    double basePrice = 0.0;                                     // тариф події
    ParticipantCategory category = ParticipantCategory::Regular; // категорія учасника
    std::chrono::sys_days registrationDate{};                    // дата реєстрації
    std::chrono::sys_days eventDate{};                           // дата проведення події
};

class IPricingStrategy {
public:
    virtual ~IPricingStrategy() = default;
    [[nodiscard]] virtual double calculate(const PricingContext& context) const = 0;
    [[nodiscard]] virtual std::string name() const = 0;
    [[nodiscard]] virtual std::string description() const = 0;
};

// 1) Базова стратегія — фіксований тариф події без змін.
class BasePricingStrategy final : public IPricingStrategy {
public:
    [[nodiscard]] double calculate(const PricingContext& context) const override;
    [[nodiscard]] std::string name() const override;
    [[nodiscard]] std::string description() const override;
};

// 2) Категорійна стратегія — множник залежно від категорії учасника:
//    студент −50 %, звичайний учасник 100 %, запрошений гість — безкоштовно.
class CategoryPricingStrategy final : public IPricingStrategy {
public:
    [[nodiscard]] double calculate(const PricingContext& context) const override;
    [[nodiscard]] std::string name() const override;
    [[nodiscard]] std::string description() const override;
    [[nodiscard]] static double multiplierFor(ParticipantCategory category);
};

// 3) Динамічна стратегія — тариф залежить від того, за скільки днів до події
//    відбувається реєстрація (шкала часових правил):
//      ≥ 30 днів  — рання реєстрація, −25 %
//      14–29 днів — −10 %
//      3–13 днів  — базовий тариф
//      0–2 дні    — реєстрація «в останню хвилину», +20 %
class DynamicPricingStrategy final : public IPricingStrategy {
public:
    struct Rule {
        int minDaysBefore;  // нижня межа (включно)
        double multiplier;  // коефіцієнт до базового тарифу
        std::string label;
    };

    DynamicPricingStrategy();
    explicit DynamicPricingStrategy(std::vector<Rule> rules);

    [[nodiscard]] double calculate(const PricingContext& context) const override;
    [[nodiscard]] std::string name() const override;
    [[nodiscard]] std::string description() const override;
    [[nodiscard]] const Rule& ruleFor(int daysBefore) const;

private:
    std::vector<Rule> rules_; // впорядковані за спаданням minDaysBefore
};

// Вибір стратегії за назвою (для меню консолі)
enum class PricingKind { Base, Category, Dynamic };
[[nodiscard]] std::unique_ptr<IPricingStrategy> makePricingStrategy(PricingKind kind);

// Контекст патерну Strategy
class PricingCalculator {
public:
    PricingCalculator(); // за замовчуванням — базова стратегія
    explicit PricingCalculator(std::unique_ptr<IPricingStrategy> strategy);

    void setStrategy(std::unique_ptr<IPricingStrategy> strategy);
    [[nodiscard]] const IPricingStrategy& strategy() const noexcept { return *strategy_; }
    [[nodiscard]] double calculate(const PricingContext& context) const;

private:
    std::unique_ptr<IPricingStrategy> strategy_;
};

} // namespace eventmgr
