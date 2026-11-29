// Тести трьох бізнес-правил: коректні та некоректні сценарії.
#include "TestFixture.h"

namespace eventmgr::test {

// Правило 1: реєстрація можлива лише для події у стані відкритої реєстрації
TEST_F(EventManagerTest, Rule1_RegistrationAllowedOnlyWhenRegistrationOpen) {
    // Некоректно: подія у стані Draft
    try {
        registrationService->registerParticipant(request(draftId, "x@test.com"));
        FAIL() << "очікувалося RegistrationNotOpenException";
    } catch (const RegistrationNotOpenException& e) {
        EXPECT_EQ(e.ruleNumber(), 1);
    }
    // Некоректно: подія вже триває
    EXPECT_THROW(registrationService->registerParticipant(request(inProgressId, "x@test.com")),
                 RegistrationNotOpenException);
    EXPECT_TRUE(registrationRepo->findByEvent(draftId).empty());

    // Коректно: після відкриття реєстрації (перехід State) реєстрація успішна
    eventService->openRegistration(draftId);
    const auto reg = registrationService->registerParticipant(request(draftId, "x@test.com"));
    EXPECT_GT(reg.id, 0);
    EXPECT_EQ(reg.statusValue(), RegistrationStatus::Confirmed);
    EXPECT_EQ(registrationRepo->findByEvent(draftId).size(), 1U);
}

// Правило 2: кількість підтверджених реєстрацій не перевищує місткість (2 місця)
TEST_F(EventManagerTest, Rule2_ConfirmedRegistrationsDoNotExceedCapacity) {
    registrationService->registerParticipant(request(openConfId, "p1@test.com"));
    registrationService->registerParticipant(request(openConfId, "p2@test.com"));
    EXPECT_EQ(registrationService->availableSeats(openConfId), 0);

    // Некоректно: третє підтвердження
    try {
        registrationService->registerParticipant(request(openConfId, "p3@test.com"));
        FAIL() << "очікувалося CapacityExceededException";
    } catch (const CapacityExceededException& e) {
        EXPECT_EQ(e.ruleNumber(), 2);
    }
    // Лист очікування дозволено, але підтвердити не можна
    const auto pending =
        registrationService->registerParticipant(request(openConfId, "p3@test.com", ParticipantCategory::Regular, false));
    EXPECT_EQ(pending.statusValue(), RegistrationStatus::Pending);
    EXPECT_THROW(registrationService->confirmRegistration(pending.id), CapacityExceededException);
    EXPECT_EQ(registrationService->confirmedCount(openConfId), 2);

    // Коректно: після скасування однієї реєстрації місце звільняється
    const auto first = registrationRepo->findActiveByEventAndContact(openConfId, "p1@test.com");
    ASSERT_TRUE(first.has_value());
    registrationService->cancelRegistration(first->id);
    EXPECT_EQ(registrationService->confirmRegistration(pending.id).statusValue(), RegistrationStatus::Confirmed);
    EXPECT_EQ(registrationService->confirmedCount(openConfId), 2);
}

// Правило 3: один учасник не може мати кількох активних реєстрацій на одну подію
TEST_F(EventManagerTest, Rule3_NoDuplicateActiveRegistrationForSameParticipant) {
    const auto original = registrationService->registerParticipant(
        request(openConfId, "ivan@test.com", ParticipantCategory::Regular, false));

    // Некоректно: той самий контакт (інший регістр і пробіли) — навіть для Pending
    try {
        registrationService->registerParticipant(request(openConfId, "  IVAN@Test.com "));
        FAIL() << "очікувалося DuplicateRegistrationException";
    } catch (const DuplicateRegistrationException& e) {
        EXPECT_EQ(e.ruleNumber(), 3);
    }
    EXPECT_EQ(registrationRepo->findByEvent(openConfId).size(), 1U);

    // Коректно: інший учасник реєструється без проблем
    EXPECT_NO_THROW(registrationService->registerParticipant(request(openConfId, "petro@test.com")));

    // Коректно: після скасування (неактивна реєстрація) повторна реєстрація дозволена
    registrationService->cancelRegistration(original.id);
    const auto again = registrationService->registerParticipant(request(openConfId, "ivan@test.com"));
    EXPECT_NE(again.id, original.id);
    EXPECT_EQ(again.statusValue(), RegistrationStatus::Confirmed);
}

} // namespace eventmgr::test
