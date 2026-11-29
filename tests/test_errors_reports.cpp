// Тести обробки помилкових ситуацій та аналітичних звітів.
#include "TestFixture.h"

namespace eventmgr::test {

// Розмежування помилок предметної області та помилок зберігання даних
TEST_F(EventManagerTest, ErrorHandling_DomainAndStorageErrorsAreDistinguished) {
    // Неіснуюча сутність — помилка предметної області, не БД
    try {
        (void)eventService->getEvent(9999);
        FAIL() << "очікувалося EntityNotFoundException";
    } catch (const StorageException&) {
        FAIL() << "не повинно бути StorageException";
    } catch (const DomainException& e) {
        EXPECT_NE(dynamic_cast<const EntityNotFoundException*>(&e), nullptr);
        EXPECT_NE(std::string(e.what()).find("9999"), std::string::npos); // інформативне повідомлення
    }
    EXPECT_THROW(registrationService->confirmRegistration(9999), EntityNotFoundException);

    // Валідація даних у бізнес-логіці
    EXPECT_THROW(eventService->createEvent({"", "Мітап", "", "2030-01-01", "Київ", 10, 0.0}), ValidationException);
    EXPECT_THROW(eventService->createEvent({"Подія", "Мітап", "", "31.12.2030", "Київ", 10, 0.0}), ValidationException);
    EXPECT_THROW(eventService->createEvent({"Подія", "Мітап", "", "2030-01-01", "Київ", 0, 0.0}), ValidationException);
    EXPECT_THROW(registrationService->registerParticipant(request(openConfId, "   ")), ValidationException);

    // Помилки рівня БД: CHECK-обмеження, FOREIGN KEY, недоступний файл
    Event invalid{0, "Без місць", "Мітап", "", "2030-01-01", "Київ", 0, 10.0, "Draft"};
    EXPECT_THROW(eventRepo->add(invalid), StorageException);
    Registration orphan{0, 4242, "Нікто", "x@test.com", "2030-01-01", "Pending", "Regular", 0.0};
    EXPECT_THROW(registrationRepo->add(orphan), StorageException);
    EXPECT_THROW(Database("Z:/немає/такої/теки/test.db"), StorageException);

    // Повторне скасування реєстрації — помилка предметної області
    const auto cancelled = registrationRepo->findByEventAndStatus(inProgressId, RegistrationStatus::Cancelled);
    ASSERT_EQ(cancelled.size(), 1U);
    EXPECT_THROW(registrationService->cancelRegistration(cancelled.front().id), DomainException);

    // Обидві гілки ієрархії перехоплюються базовим AppException
    EXPECT_THROW(eventRepo->add(invalid), AppException);
    EXPECT_THROW((void)eventService->getEvent(9999), AppException);

    // Після помилок цілісність даних не порушена
    EXPECT_EQ(eventRepo->getAll().size(), 3U);
    EXPECT_EQ(registrationRepo->getAll().size(), 3U);
}

// Звіти над контрольованими даними та std::optional для порожньої вибірки
TEST_F(EventManagerTest, Reports_StatisticsPopularityAndEmptySelection) {
    const auto stats = reports().descriptiveStatistics();
    EXPECT_EQ(stats.totalEvents, 3U);
    EXPECT_EQ(stats.eventsByCategory.at("Концерт"), 1U);
    EXPECT_EQ(stats.totalRegistrations, 3U);
    EXPECT_EQ(stats.totalParticipants, 2U);
    ASSERT_TRUE(stats.averageParticipantsPerEvent.has_value());
    EXPECT_NEAR(*stats.averageParticipantsPerEvent, 2.0 / 3.0, 1e-9);
    EXPECT_EQ(stats.registrationsByStatus.at(toDisplay(RegistrationStatus::Confirmed)), 2U);
    EXPECT_EQ(stats.registrationsByStatus.at(toDisplay(RegistrationStatus::Cancelled)), 1U);
    EXPECT_DOUBLE_EQ(stats.minPrice.value(), 300.0);
    EXPECT_DOUBLE_EQ(stats.maxPrice.value(), 1000.0);

    const auto popularity = reports().popularity(2);
    ASSERT_EQ(popularity.topByParticipants.size(), 2U);
    EXPECT_EQ(popularity.topByParticipants.front().eventId, inProgressId);
    EXPECT_DOUBLE_EQ(popularity.sortedByFillRate.front().fillRate, 0.4); // 2 з 5
    ASSERT_TRUE(popularity.highestDemand.has_value());
    EXPECT_EQ(popularity.highestDemand->eventId, inProgressId);
    EXPECT_TRUE(popularity.highDemandEvents.empty()); // жодна подія не досягла 80%
    EXPECT_DOUBLE_EQ(popularity.totalRevenue, 450.0);   // 300 + 150 (скасована не враховується)
    EXPECT_EQ(popularity.byCategory.size(), 3U);

    const auto dynamics = reports().registrationDynamics();
    ASSERT_EQ(dynamics.months.size(), 1U);
    EXPECT_EQ(dynamics.peakMonth->month, "2030-05");
    EXPECT_NEAR(dynamics.cancellationRate.value(), 1.0 / 3.0, 1e-9);

    // Звіти не змінюють дані в БД
    EXPECT_EQ(registrationRepo->getAll().size(), 3U);

    // Порожня вибірка → std::nullopt замість ділення на нуль
    db->clearAll();
    const auto empty = reports().descriptiveStatistics();
    EXPECT_EQ(empty.totalEvents, 0U);
    EXPECT_FALSE(empty.averageParticipantsPerEvent.has_value());
    EXPECT_FALSE(empty.averagePrice.has_value());
    EXPECT_FALSE(reports().popularity().highestDemand.has_value());
    EXPECT_FALSE(reports().registrationDynamics().peakMonth.has_value());
    EXPECT_FALSE(reports().eventLoad(inProgressId).has_value());
}

} // namespace eventmgr::test
