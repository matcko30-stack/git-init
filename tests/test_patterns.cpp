// Тести патернів Strategy (розрахунок вартості) і State (життєвий цикл події).
#include "TestFixture.h"

#include "eventmgr/common/DateUtils.h"

namespace eventmgr::test {

namespace {
PricingContext context(ParticipantCategory category, int daysBefore) {
    const auto eventDay = date::parse("2030-06-30");
    return PricingContext{1000.0, category, eventDay - std::chrono::days{daysBefore}, eventDay};
}
} // namespace

// Strategy: однакові вхідні дані — різні алгоритми; заміна стратегії під час виконання
TEST_F(EventManagerTest, PricingStrategies_CalculateCostAndCanBeSwitchedAtRuntime) {
    const BasePricingStrategy base;
    const CategoryPricingStrategy category;
    const DynamicPricingStrategy dynamic;

    // Базова — завжди тариф події
    EXPECT_DOUBLE_EQ(base.calculate(context(ParticipantCategory::Student, 40)), 1000.0);
    EXPECT_DOUBLE_EQ(base.calculate(context(ParticipantCategory::Guest, 1)), 1000.0);

    // Категорійна — залежить лише від категорії учасника
    EXPECT_DOUBLE_EQ(category.calculate(context(ParticipantCategory::Regular, 40)), 1000.0);
    EXPECT_DOUBLE_EQ(category.calculate(context(ParticipantCategory::Student, 40)), 500.0);
    EXPECT_DOUBLE_EQ(category.calculate(context(ParticipantCategory::Guest, 40)), 0.0);

    // Динамічна — залежить від часу реєстрації (межі шкали)
    EXPECT_DOUBLE_EQ(dynamic.calculate(context(ParticipantCategory::Student, 30)), 750.0);
    EXPECT_DOUBLE_EQ(dynamic.calculate(context(ParticipantCategory::Regular, 29)), 900.0);
    EXPECT_DOUBLE_EQ(dynamic.calculate(context(ParticipantCategory::Regular, 14)), 900.0);
    EXPECT_DOUBLE_EQ(dynamic.calculate(context(ParticipantCategory::Regular, 13)), 1000.0);
    EXPECT_DOUBLE_EQ(dynamic.calculate(context(ParticipantCategory::Regular, 3)), 1000.0);
    EXPECT_DOUBLE_EQ(dynamic.calculate(context(ParticipantCategory::Regular, 2)), 1200.0);
    EXPECT_DOUBLE_EQ(dynamic.calculate(context(ParticipantCategory::Regular, 0)), 1200.0);

    // Контекст: заміна стратегії без зміни коду сервісу.
    // Воркшоп: 400 грн, 2030-06-15; реєстрація студентів 2030-05-01 (за 45 днів)
    eventService->openRegistration(draftId);
    const std::vector<std::pair<PricingKind, double>> expected{
        {PricingKind::Base, 400.0}, {PricingKind::Category, 200.0}, {PricingKind::Dynamic, 300.0}};
    int n = 0;
    for (const auto& [kind, price] : expected) {
        registrationService->setPricingStrategy(makePricingStrategy(kind));
        const auto reg = registrationService->registerParticipant(
            request(draftId, "student" + std::to_string(++n) + "@test.com", ParticipantCategory::Student));
        EXPECT_DOUBLE_EQ(reg.paidAmount, price) << registrationService->pricingStrategy().name();
        EXPECT_DOUBLE_EQ(registrationRepo->getById(reg.id)->paidAmount, price);
    }
    EXPECT_THROW(registrationService->setPricingStrategy(nullptr), ValidationException);
}

// State: допустима послідовність переходів і відхилення недопустимих
TEST_F(EventManagerTest, EventState_ValidLifecycleAndRejectedTransitions) {
    const auto event = eventService->createEvent(
        {"Нова подія", "Мітап", "опис", "2030-07-01", "Київ", 20, 100.0});
    EXPECT_EQ(statusInDb(event.id), EventStatus::Draft);
    EXPECT_EQ(eventService->allowedActions(event.id),
              (std::vector{EventAction::OpenRegistration, EventAction::Cancel}));

    // Недопустимо з Draft: розпочати або завершити
    EXPECT_THROW(eventService->startEvent(event.id), InvalidStateTransitionException);
    EXPECT_THROW(eventService->completeEvent(event.id), InvalidStateTransitionException);
    EXPECT_EQ(statusInDb(event.id), EventStatus::Draft); // стан у БД не змінився

    // Допустима послідовність організації заходу (з повторним відкриттям)
    eventService->openRegistration(event.id);
    EXPECT_EQ(statusInDb(event.id), EventStatus::RegistrationOpen);
    eventService->closeRegistration(event.id);
    EXPECT_EQ(statusInDb(event.id), EventStatus::RegistrationClosed);
    eventService->openRegistration(event.id);
    EXPECT_EQ(statusInDb(event.id), EventStatus::RegistrationOpen);
    eventService->closeRegistration(event.id);
    eventService->startEvent(event.id);
    EXPECT_EQ(statusInDb(event.id), EventStatus::InProgress);
    eventService->completeEvent(event.id);
    EXPECT_EQ(statusInDb(event.id), EventStatus::Completed);

    // Завершену подію не можна повторно активувати чи скасувати
    EXPECT_THROW(eventService->openRegistration(event.id), InvalidStateTransitionException);
    EXPECT_THROW(eventService->startEvent(event.id), InvalidStateTransitionException);
    EXPECT_THROW(eventService->cancelEvent(event.id), InvalidStateTransitionException);
    EXPECT_TRUE(eventService->allowedActions(event.id).empty());
    EXPECT_EQ(statusInDb(event.id), EventStatus::Completed);

    // Скасована подія — теж кінцевий стан
    eventService->cancelEvent(draftId);
    EXPECT_THROW(eventService->openRegistration(draftId), InvalidStateTransitionException);
    EXPECT_EQ(statusInDb(draftId), EventStatus::Cancelled);
}

} // namespace eventmgr::test
