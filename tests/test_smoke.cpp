// Початкова перевірка збирання: базові утиліти та перелічення.
#include "eventmgr/common/DateUtils.h"
#include "eventmgr/common/Exceptions.h"
#include "eventmgr/model/Enums.h"

#include <gtest/gtest.h>

using namespace eventmgr;

TEST(Smoke, DateAndEnumConversions) {
    const auto day = date::parse("2026-03-15");
    EXPECT_EQ(date::format(day), "2026-03-15");
    EXPECT_FALSE(date::tryParse("2026-02-30").has_value());
    EXPECT_THROW((void)date::parse("15.03.2026"), ValidationException);

    EXPECT_EQ(eventStatusFromCode(toCode(EventStatus::InProgress)), EventStatus::InProgress);
    EXPECT_FALSE(eventStatusFromCode("Unknown").has_value());
}

#include "eventmgr/db/Database.h"
#include "eventmgr/db/SqliteRepositories.h"

#include <memory>

TEST(Smoke, RepositoryRoundTripAndRollback) {
    auto db = std::make_shared<Database>(":memory:");
    db->initSchema();
    SqliteEventRepository events(db);
    SqliteRegistrationRepository regs(db);

    Event e{0, "Тестова подія", "Воркшоп", "опис", "2026-05-01", "Київ", 2, 100.0, "Draft"};
    const int id = events.add(e);
    EXPECT_GT(id, 0);
    ASSERT_TRUE(events.getById(id).has_value());
    EXPECT_EQ(events.getById(id)->title, "Тестова подія");

    Registration r{0, id, "Іван Петренко", "ivan@ex.com", "2026-04-01", "Confirmed", "Student", 50.0};
    regs.add(r);
    EXPECT_EQ(regs.countByEventAndStatus(id, RegistrationStatus::Confirmed), 1);

    // ROLLBACK: зміни всередині транзакції відкочуються
    EXPECT_THROW(db->runInTransaction([&] {
        r.setStatus(RegistrationStatus::Cancelled);
        regs.update(r);
        throw DomainException("штучна помилка");
    }),
                 DomainException);
    EXPECT_EQ(regs.countByEventAndStatus(id, RegistrationStatus::Confirmed), 1);

    // Порушення CHECK-обмеження → StorageException
    Event bad{0, "Погана", "Воркшоп", "", "2026-05-01", "Київ", 0, 10.0, "Draft"};
    EXPECT_THROW(events.add(bad), StorageException);

    // Каскадне видалення
    EXPECT_TRUE(events.remove(id));
    EXPECT_TRUE(regs.findByEvent(id).empty());
}
