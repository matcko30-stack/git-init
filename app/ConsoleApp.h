#pragma once
// Консольний застосунок: меню користувача та демонстраційний сценарій.
// Працює з даними виключно через публічний інтерфейс бібліотек
// eventdb / eventcore (жодних SQL-запитів у цьому коді).

#include "eventmgr/db/Database.h"
#include "eventmgr/db/SqliteRepositories.h"
#include "eventmgr/report/ReportService.h"
#include "eventmgr/service/EventService.h"
#include "eventmgr/service/RegistrationService.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace app {

class ConsoleApp {
public:
    explicit ConsoleApp(const std::string& dbPath);

    // Інтерактивне меню
    int run();

    // Покрокова демонстрація всіх вимог (на тимчасовій БД у пам'яті)
    static int runDemo();

    // Заповнення БД демонстраційними даними (якщо порожня або force)
    void seed(bool force);

private:
    // Обгортка, що перехоплює та класифікує виключення
    void guarded(const std::function<void()>& action);

    // Пункти меню
    void showEvents();
    void createEvent();
    void changeEventState();
    void registerParticipant();
    void confirmRegistration();
    void cancelRegistration();
    void showRegistrations();
    void cancelEvent();
    void deleteEvent();
    void searchEvents();
    void choosePricingStrategy();
    void showReports();

    // Демонстрація
    void demo();

    // Виведення
    void printEvents(const std::vector<eventmgr::Event>& events) const;
    void printRegistrations(const std::vector<eventmgr::Registration>& registrations) const;
    void printDescriptive(const eventmgr::DescriptiveStatistics& stats) const;
    void printPopularity(const eventmgr::PopularityReport& report) const;
    void printDynamics(const eventmgr::RegistrationDynamics& report) const;
    void printPricingComparison() const;

    int askEventId(const std::string& prompt);

    std::shared_ptr<eventmgr::Database> db_;
    std::shared_ptr<eventmgr::SqliteEventRepository> eventRepo_;
    std::shared_ptr<eventmgr::SqliteRegistrationRepository> registrationRepo_;
    eventmgr::EventService events_;
    eventmgr::RegistrationService registrations_;
    eventmgr::ReportService reports_;
};

} // namespace app
