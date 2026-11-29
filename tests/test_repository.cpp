// Тест основних операцій Repository та взаємодії з тестовою БД.
#include "TestFixture.h"

#include <algorithm>
#include <ranges>

namespace eventmgr::test {

namespace {
std::vector<int> ids(const std::vector<Event>& events) {
    auto view = events | std::views::transform(&Event::id);
    return {view.begin(), view.end()};
}
} // namespace

TEST_F(EventManagerTest, Repository_CrudAndCriteriaQueries) {
    // 3. Колекція (впорядкована за датою проведення)
    EXPECT_EQ(ids(eventRepo->getAll()), (std::vector{inProgressId, draftId, openConfId}));

    // 1. Додавання та 2. отримання за ID
    Event added{0, "Нова", "Воркшоп", "опис", "2030-08-01", "Дніпро", 15, 250.0, "Draft"};
    const int newId = eventRepo->add(added);
    EXPECT_EQ(added.id, newId);
    const auto loaded = eventRepo->getById(newId);
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->title, "Нова");
    EXPECT_EQ(loaded->maxParticipants, 15);
    EXPECT_FALSE(eventRepo->getById(9999).has_value());

    // 4. Вибірки за критеріями предметної області
    EXPECT_EQ(ids(eventRepo->findByCategory("Воркшоп")), (std::vector{draftId, newId}));
    EXPECT_EQ(ids(eventRepo->findByStatus(EventStatus::InProgress)), std::vector{inProgressId});
    EXPECT_EQ(ids(eventRepo->findByDateRange("2030-06-10", "2030-06-30")), (std::vector{draftId, openConfId}));
    EXPECT_EQ(ids(eventRepo->findByPriceRange(300.0, 400.0)), (std::vector{inProgressId, draftId}));

    EXPECT_EQ(registrationRepo->findByEvent(inProgressId).size(), 3U);
    EXPECT_EQ(registrationRepo->findByStatus(RegistrationStatus::Confirmed).size(), 2U);
    EXPECT_EQ(registrationRepo->countByEventAndStatus(inProgressId, RegistrationStatus::Cancelled), 1);
    EXPECT_TRUE(registrationRepo->findActiveByEventAndContact(inProgressId, "a@test.com").has_value());
    EXPECT_FALSE(registrationRepo->findActiveByEventAndContact(inProgressId, "c@test.com").has_value()); // скасована

    // Оновлення
    auto event = *eventRepo->getById(newId);
    event.price = 275.5;
    eventRepo->update(event);
    EXPECT_DOUBLE_EQ(eventRepo->getById(newId)->price, 275.5);

    // 5. Видалення (з каскадним видаленням реєстрацій)
    EXPECT_TRUE(eventRepo->remove(inProgressId));
    EXPECT_FALSE(eventRepo->getById(inProgressId).has_value());
    EXPECT_TRUE(registrationRepo->findByEvent(inProgressId).empty());
    EXPECT_FALSE(eventRepo->remove(inProgressId)); // повторно — запису вже немає
    EXPECT_EQ(eventRepo->getAll().size(), 3U);
}

} // namespace eventmgr::test
