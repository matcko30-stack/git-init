#pragma once
// Спільна тестова фікстура.
//
// Кожен тест працює з ОКРЕМОЮ файловою тестовою БД (test_<назва тесту>.db),
// яка перед тестом видаляється та створюється заново з контрольованими
// початковими даними. Тому тести незалежні та відтворювані.
//
// Початкові дані:
//   Подія 1 «Конференція C++»  — Конференція, 2030-06-30, місткість 2,  1000 грн, RegistrationOpen
//   Подія 2 «Воркшоп SQLite»   — Воркшоп,     2030-06-15, місткість 10,  400 грн, Draft
//   Подія 3 «Концерт»          — Концерт,     2030-06-01, місткість 5,   300 грн, InProgress
//     Реєстрація 1: a@test.com, 2030-05-01, Confirmed, Regular, 300 грн
//     Реєстрація 2: b@test.com, 2030-05-20, Confirmed, Student, 150 грн
//     Реєстрація 3: c@test.com, 2030-05-25, Cancelled, Regular, 300 грн

#include "eventmgr/common/Exceptions.h"
#include "eventmgr/db/Database.h"
#include "eventmgr/db/SqliteRepositories.h"
#include "eventmgr/report/ReportService.h"
#include "eventmgr/service/EventService.h"
#include "eventmgr/service/RegistrationService.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace eventmgr::test {

class EventManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Окремий файл для кожного тесту — тести можна запускати паралельно
        dbFile = std::string("test_") + ::testing::UnitTest::GetInstance()->current_test_info()->name() + ".db";
        std::filesystem::remove(dbFile);
        db = std::make_shared<Database>(dbFile);
        db->initSchema();
        db->setTransactionListener([this](TransactionEvent e) { transactionLog.push_back(e); });
        eventRepo = std::make_shared<SqliteEventRepository>(db);
        registrationRepo = std::make_shared<SqliteRegistrationRepository>(db);
        eventService = std::make_unique<EventService>(db, eventRepo, registrationRepo);
        registrationService = std::make_unique<RegistrationService>(eventRepo, registrationRepo);
        seed();
    }

    void TearDown() override {
        reportService.reset();
        registrationService.reset();
        eventService.reset();
        registrationRepo.reset();
        eventRepo.reset();
        db.reset(); // закриваємо з'єднання перед видаленням файлу
        std::filesystem::remove(dbFile);
    }

    ReportService& reports() {
        if (!reportService) {
            reportService = std::make_unique<ReportService>(eventRepo, registrationRepo);
        }
        return *reportService;
    }

    // Запит на реєстрацію з фіксованою датою (детермінований розрахунок ціни)
    static RegistrationRequest request(int eventId, const std::string& contact,
                                       ParticipantCategory category = ParticipantCategory::Regular,
                                       bool confirm = true, const std::string& date = "2030-05-01") {
        return RegistrationRequest{eventId, "Учасник " + contact, contact, category, date, confirm};
    }

    [[nodiscard]] EventStatus statusInDb(int eventId) const { return eventRepo->getById(eventId)->statusValue(); }

    std::string dbFile;
    std::shared_ptr<Database> db;
    std::shared_ptr<SqliteEventRepository> eventRepo;
    std::shared_ptr<SqliteRegistrationRepository> registrationRepo;
    std::unique_ptr<EventService> eventService;
    std::unique_ptr<RegistrationService> registrationService;
    std::unique_ptr<ReportService> reportService;
    std::vector<TransactionEvent> transactionLog;

    int openConfId = 0;   // подія 1
    int draftId = 0;      // подія 2
    int inProgressId = 0; // подія 3

private:
    void seed() {
        Event conf{0, "Конференція C++", "Конференція", "", "2030-06-30", "Київ", 2, 1000.0, "RegistrationOpen"};
        Event workshop{0, "Воркшоп SQLite", "Воркшоп", "", "2030-06-15", "Львів", 10, 400.0, "Draft"};
        Event concert{0, "Концерт", "Концерт", "", "2030-06-01", "Одеса", 5, 300.0, "InProgress"};
        openConfId = eventRepo->add(conf);
        draftId = eventRepo->add(workshop);
        inProgressId = eventRepo->add(concert);

        Registration r1{0, inProgressId, "Учасник А", "a@test.com", "2030-05-01", "Confirmed", "Regular", 300.0};
        Registration r2{0, inProgressId, "Учасник Б", "b@test.com", "2030-05-20", "Confirmed", "Student", 150.0};
        Registration r3{0, inProgressId, "Учасник В", "c@test.com", "2030-05-25", "Cancelled", "Regular", 300.0};
        registrationRepo->add(r1);
        registrationRepo->add(r2);
        registrationRepo->add(r3);
    }
};

} // namespace eventmgr::test
