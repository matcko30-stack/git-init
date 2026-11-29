#include "ConsoleApp.h"

#include "ConsoleIO.h"
#include "SampleData.h"

#include "eventmgr/common/DateUtils.h"
#include "eventmgr/common/Exceptions.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <limits>

namespace app {

using namespace eventmgr;
using console::clip;
using console::money;
using console::pad;
using console::percent;

namespace {

// Журналювання подій транзакцій у консоль
void attachTransactionLogger(Database& db) {
    db.setTransactionListener([](TransactionEvent event) {
        switch (event) {
        case TransactionEvent::Begin: std::cout << "    ↳ BEGIN TRANSACTION\n"; break;
        case TransactionEvent::Commit: std::cout << "    ↳ COMMIT — зміни зафіксовано\n"; break;
        case TransactionEvent::Rollback: std::cout << "    ↳ ROLLBACK — усі зміни транзакції відкочено\n"; break;
        }
    });
}

std::shared_ptr<Database> openDatabase(const std::string& path) {
    auto db = std::make_shared<Database>(path);
    db->initSchema();
    attachTransactionLogger(*db);
    return db;
}

ParticipantCategory askCategory() {
    std::cout << "  Категорія учасника: 1 — " << toDisplay(ParticipantCategory::Regular) << ", 2 — "
              << toDisplay(ParticipantCategory::Student) << ", 3 — " << toDisplay(ParticipantCategory::Guest) << '\n';
    const int choice = console::readInt("  Ваш вибір: ", 1, 3);
    constexpr std::array kMap{ParticipantCategory::Regular, ParticipantCategory::Student, ParticipantCategory::Guest};
    return kMap[static_cast<std::size_t>(choice - 1)];
}

std::string askDate(const std::string& prompt) {
    for (;;) {
        const auto text = console::readRequired(prompt);
        if (date::tryParse(text)) {
            return text;
        }
        console::error("дата має бути у форматі РРРР-ММ-ДД");
    }
}

// Демонстраційний крок: очікувана помилка
template <typename Func>
void expectFailure(const std::string& description, Func&& func) {
    std::cout << "  ▸ " << description << '\n';
    try {
        func();
        console::error("очікувалася помилка, але операція виконалася");
    } catch (const BusinessRuleException& e) {
        std::cout << "    ✗ [BusinessRuleException, правило №" << e.ruleNumber() << "] " << e.what() << '\n';
    } catch (const InvalidStateTransitionException& e) {
        std::cout << "    ✗ [InvalidStateTransitionException] " << e.what() << '\n';
    } catch (const DomainException& e) {
        std::cout << "    ✗ [DomainException] " << e.what() << '\n';
    } catch (const StorageException& e) {
        std::cout << "    ✗ [StorageException] " << e.what() << '\n';
    }
}

void step(const std::string& text) { std::cout << "  ▸ " << text << '\n'; }

} // namespace

ConsoleApp::ConsoleApp(const std::string& dbPath)
    : db_(openDatabase(dbPath)),
      eventRepo_(std::make_shared<SqliteEventRepository>(db_)),
      registrationRepo_(std::make_shared<SqliteRegistrationRepository>(db_)),
      events_(db_, eventRepo_, registrationRepo_),
      registrations_(eventRepo_, registrationRepo_),
      reports_(eventRepo_, registrationRepo_) {}

// ============================================================ обробка помилок
void ConsoleApp::guarded(const std::function<void()>& action) {
    try {
        action();
    } catch (const BusinessRuleException& e) {
        console::error("[бізнес-правило №" + std::to_string(e.ruleNumber()) + "] " + e.what());
    } catch (const InvalidStateTransitionException& e) {
        console::error(std::string("[стан події] ") + e.what());
    } catch (const DomainException& e) {
        console::error(std::string("[предметна область] ") + e.what());
    } catch (const StorageException& e) {
        console::error(std::string("[зберігання даних] ") + e.what());
    } catch (const AppException& e) {
        console::error(e.what());
    }
}

// ============================================================ меню
int ConsoleApp::run() {
    std::cout << "\n  Система управління подіями та реєстрацією учасників\n"
              << "  База даних: " << db_->path() << '\n';
    for (;;) {
        std::cout << "\n┌──────────────────────────── ГОЛОВНЕ МЕНЮ ────────────────────────────┐\n"
                  << "│  1. Список подій                    8. Скасувати подію (транзакція)  │\n"
                  << "│  2. Створити подію                  9. Видалити подію                │\n"
                  << "│  3. Змінити стан події             10. Пошук подій за критеріями     │\n"
                  << "│  4. Зареєструвати учасника         11. Стратегія ціноутворення       │\n"
                  << "│  5. Підтвердити реєстрацію         12. Аналітичні звіти              │\n"
                  << "│  6. Скасувати реєстрацію           13. Заповнити демо-даними         │\n"
                  << "│  7. Реєстрації події               14. Демонстраційний сценарій      │\n"
                  << "│  0. Вихід                                                            │\n"
                  << "└──────────────────────────────────────────────────────────────────────┘\n"
                  << "  Поточна стратегія ціни: " << registrations_.pricingStrategy().name() << '\n';

        const auto line = console::readLine("  Оберіть пункт: ");
        if (!line || *line == "0") {
            std::cout << "  До побачення!\n";
            return 0;
        }
        int choice = -1;
        try {
            choice = std::stoi(*line);
        } catch (const std::exception&) {
            console::error("введіть номер пункту меню");
            continue;
        }
        try {
            switch (choice) {
            case 1: guarded([this] { showEvents(); }); break;
            case 2: guarded([this] { createEvent(); }); break;
            case 3: guarded([this] { changeEventState(); }); break;
            case 4: guarded([this] { registerParticipant(); }); break;
            case 5: guarded([this] { confirmRegistration(); }); break;
            case 6: guarded([this] { cancelRegistration(); }); break;
            case 7: guarded([this] { showRegistrations(); }); break;
            case 8: guarded([this] { cancelEvent(); }); break;
            case 9: guarded([this] { deleteEvent(); }); break;
            case 10: guarded([this] { searchEvents(); }); break;
            case 11: guarded([this] { choosePricingStrategy(); }); break;
            case 12: guarded([this] { showReports(); }); break;
            case 13: guarded([this] { seed(true); }); break;
            case 14: runDemo(); break;
            default: console::error("немає такого пункту меню");
            }
        } catch (const std::runtime_error&) {
            // ввід завершено (EOF) під час діалогу
            std::cout << "\n  Ввід завершено. До побачення!\n";
            return 0;
        }
    }
}

void ConsoleApp::seed(bool force) {
    if (!force && !events_.listEvents().empty()) {
        return;
    }
    if (force && !events_.listEvents().empty()) {
        const auto answer = console::readLine("  Усі наявні дані буде видалено. Продовжити? (т/н): ");
        if (!answer || (*answer != "т" && *answer != "Т" && *answer != "y" && *answer != "Y")) {
            console::info("Скасовано.");
            return;
        }
    }
    db_->setTransactionListener(nullptr); // без журналу транзакцій під час заповнення
    db_->clearAll();
    const auto summary = seedSampleData(events_, registrations_);
    attachTransactionLogger(*db_);
    console::success("Додано подій: " + std::to_string(summary.events) +
                     ", реєстрацій: " + std::to_string(summary.registrations));
}

int ConsoleApp::askEventId(const std::string& prompt) {
    return console::readInt(prompt, 1, std::numeric_limits<int>::max());
}

// ============================================================ пункти меню
void ConsoleApp::showEvents() {
    console::title("Список подій");
    printEvents(events_.listEvents());
}

void ConsoleApp::createEvent() {
    console::title("Створення події");
    EventDraft draft;
    draft.title = console::readRequired("  Назва: ");
    draft.category = console::readRequired("  Категорія (Конференція, Воркшоп, Мітап...): ");
    draft.description = console::readLine("  Опис: ").value_or("");
    draft.eventDate = askDate("  Дата проведення (РРРР-ММ-ДД): ");
    draft.location = console::readRequired("  Місце проведення: ");
    draft.maxParticipants = console::readInt("  Максимальна кількість учасників: ", 1, 100000);
    draft.price = console::readDouble("  Вартість участі, грн: ", 0.0);
    const auto event = events_.createEvent(draft);
    console::success("Подію створено, ID=" + std::to_string(event.id) + ", стан: " + toDisplay(event.statusValue()));
}

void ConsoleApp::changeEventState() {
    console::title("Зміна стану події (State)");
    const int id = askEventId("  ID події: ");
    const auto event = events_.getEvent(id);
    std::cout << "  Подія «" << event.title << "», поточний стан: " << toDisplay(event.statusValue()) << '\n';

    // Показуємо всі дії — недопустимі теж, щоб продемонструвати обробку помилки
    constexpr std::array kActions{EventAction::OpenRegistration, EventAction::CloseRegistration, EventAction::Start,
                                  EventAction::Complete, EventAction::Cancel};
    const auto allowed = events_.allowedActions(id);
    for (std::size_t i = 0; i < kActions.size(); ++i) {
        const bool ok = std::ranges::find(allowed, kActions[i]) != allowed.end();
        std::cout << "   " << i + 1 << ". " << pad(toDisplay(kActions[i]), 22) << (ok ? "" : " (недоступно)") << '\n';
    }
    const int choice = console::readInt("  Дія: ", 1, static_cast<int>(kActions.size()));
    const auto updated = events_.changeState(id, kActions[static_cast<std::size_t>(choice - 1)]);
    console::success("Новий стан події: " + toDisplay(updated.statusValue()));
}

void ConsoleApp::registerParticipant() {
    console::title("Реєстрація учасника");
    RegistrationRequest request;
    request.eventId = askEventId("  ID події: ");
    const auto event = events_.getEvent(request.eventId);
    std::cout << "  Подія «" << event.title << "», вільних місць: " << registrations_.availableSeats(event.id)
              << " з " << event.maxParticipants << '\n';
    request.participantName = console::readRequired("  ПІБ учасника: ");
    request.contact = console::readRequired("  Контакт (e-mail або телефон): ");
    request.category = askCategory();
    const auto answer = console::readLine("  Підтвердити одразу? (т/н, Enter — так): ").value_or("");
    request.confirmImmediately = !(answer == "н" || answer == "Н" || answer == "n" || answer == "N");
    std::cout << "  Стратегія «" << registrations_.pricingStrategy().name()
              << "», вартість: " << money(registrations_.quotePrice(request)) << '\n';
    const auto registration = registrations_.registerParticipant(request);
    console::success("Реєстрацію створено, ID=" + std::to_string(registration.id) + ", статус: " +
                     toDisplay(registration.statusValue()) + ", до сплати: " + money(registration.paidAmount));
}

void ConsoleApp::confirmRegistration() {
    console::title("Підтвердження реєстрації");
    const int id = console::readInt("  ID реєстрації: ", 1, std::numeric_limits<int>::max());
    const auto registration = registrations_.confirmRegistration(id);
    console::success("Реєстрацію " + std::to_string(registration.id) + " підтверджено");
}

void ConsoleApp::cancelRegistration() {
    console::title("Скасування реєстрації");
    const int id = console::readInt("  ID реєстрації: ", 1, std::numeric_limits<int>::max());
    const auto registration = registrations_.cancelRegistration(id);
    console::success("Реєстрацію " + std::to_string(registration.id) + " скасовано");
}

void ConsoleApp::showRegistrations() {
    console::title("Реєстрації події");
    const int id = askEventId("  ID події: ");
    const auto event = events_.getEvent(id);
    std::cout << "  «" << event.title << "» — підтверджено " << registrations_.confirmedCount(id) << " з "
              << event.maxParticipants << '\n';
    printRegistrations(registrationRepo_->findByEvent(id));
}

void ConsoleApp::cancelEvent() {
    console::title("Скасування події (транзакція)");
    const int id = askEventId("  ID події: ");
    const auto result = events_.cancelEvent(id);
    console::success("Подію «" + result.event.title + "» скасовано. Скасовано реєстрацій: " +
                     std::to_string(result.cancelledRegistrations) + ", до повернення: " + money(result.refundAmount));
}

void ConsoleApp::deleteEvent() {
    console::title("Видалення події");
    const int id = askEventId("  ID події: ");
    const auto event = events_.getEvent(id);
    const auto answer = console::readLine("  Видалити «" + event.title + "» разом з реєстраціями? (т/н): ");
    if (answer && (*answer == "т" || *answer == "Т" || *answer == "y")) {
        events_.deleteEvent(id);
        console::success("Подію видалено");
    } else {
        console::info("Скасовано.");
    }
}

void ConsoleApp::searchEvents() {
    console::title("Пошук подій");
    std::cout << "   1. За категорією\n   2. За станом\n   3. За діапазоном дат\n   4. За діапазоном вартості\n";
    const int choice = console::readInt("  Критерій: ", 1, 4);
    switch (choice) {
    case 1: printEvents(eventRepo_->findByCategory(console::readRequired("  Категорія: "))); break;
    case 2: {
        constexpr std::array kStatuses{EventStatus::Draft,      EventStatus::RegistrationOpen,
                                       EventStatus::RegistrationClosed, EventStatus::InProgress,
                                       EventStatus::Completed,  EventStatus::Cancelled};
        for (std::size_t i = 0; i < kStatuses.size(); ++i) {
            std::cout << "   " << i + 1 << ". " << toDisplay(kStatuses[i]) << '\n';
        }
        const int s = console::readInt("  Стан: ", 1, static_cast<int>(kStatuses.size()));
        printEvents(eventRepo_->findByStatus(kStatuses[static_cast<std::size_t>(s - 1)]));
        break;
    }
    case 3: {
        const auto from = askDate("  З (РРРР-ММ-ДД): ");
        const auto to = askDate("  По (РРРР-ММ-ДД): ");
        printEvents(eventRepo_->findByDateRange(from, to));
        break;
    }
    case 4: {
        const double min = console::readDouble("  Мінімальна вартість: ", 0.0);
        const double max = console::readDouble("  Максимальна вартість: ", min);
        printEvents(eventRepo_->findByPriceRange(min, max));
        break;
    }
    default: break;
    }
}

void ConsoleApp::choosePricingStrategy() {
    console::title("Стратегія ціноутворення (Strategy)");
    printPricingComparison();
    std::cout << "   1. Базова\n   2. Категорійна\n   3. Динамічна\n";
    const int choice = console::readInt("  Нова стратегія: ", 1, 3);
    constexpr std::array kKinds{PricingKind::Base, PricingKind::Category, PricingKind::Dynamic};
    registrations_.setPricingStrategy(makePricingStrategy(kKinds[static_cast<std::size_t>(choice - 1)]));
    console::success("Встановлено стратегію: " + registrations_.pricingStrategy().name() + " (" +
                     registrations_.pricingStrategy().description() + ")");
}

void ConsoleApp::showReports() {
    console::title("Аналітичні звіти");
    std::cout << "   1. Описова статистика\n   2. Популярність і завантаженість\n"
              << "   3. Динаміка реєстрацій (додатковий)\n   4. Усі звіти\n";
    const int choice = console::readInt("  Звіт: ", 1, 4);
    if (choice == 1 || choice == 4) printDescriptive(reports_.descriptiveStatistics());
    if (choice == 2 || choice == 4) printPopularity(reports_.popularity());
    if (choice == 3 || choice == 4) printDynamics(reports_.registrationDynamics());
}

// ============================================================ виведення
void ConsoleApp::printEvents(const std::vector<Event>& events) const {
    if (events.empty()) {
        console::info("(подій не знайдено)");
        return;
    }
    std::cout << "  " << pad("ID", 4) << pad("Назва", 36) << pad("Категорія", 13) << pad("Дата", 12)
              << pad("Стан", 21) << pad("Учасн.", 9) << "Ціна\n"
              << "  " << std::string(103, '-') << '\n';
    for (const auto& e : events) {
        const std::string seats = std::to_string(registrations_.confirmedCount(e.id)) + "/" +
                                  std::to_string(e.maxParticipants);
        std::cout << "  " << pad(std::to_string(e.id), 4) << pad(clip(e.title, 34), 36) << pad(clip(e.category, 12), 13)
                  << pad(e.eventDate, 12) << pad(toDisplay(e.statusValue()), 21) << pad(seats, 9) << money(e.price)
                  << '\n';
    }
}

void ConsoleApp::printRegistrations(const std::vector<Registration>& registrations) const {
    if (registrations.empty()) {
        console::info("(реєстрацій немає)");
        return;
    }
    std::cout << "  " << pad("ID", 5) << pad("Учасник", 22) << pad("Контакт", 22) << pad("Категорія", 19)
              << pad("Дата", 12) << pad("Статус", 22) << "Сума\n"
              << "  " << std::string(110, '-') << '\n';
    for (const auto& r : registrations) {
        std::cout << "  " << pad(std::to_string(r.id), 5) << pad(clip(r.participantName, 21), 22)
                  << pad(clip(r.contact, 21), 22) << pad(toDisplay(r.categoryValue()), 19)
                  << pad(r.registrationDate, 12) << pad(toDisplay(r.statusValue()), 22) << money(r.paidAmount) << '\n';
    }
}

void ConsoleApp::printDescriptive(const DescriptiveStatistics& s) const {
    console::title("Звіт 1. Описова статистика подій і реєстрацій");
    const auto opt = [](const std::optional<double>& v, auto fmt) { return v ? fmt(*v) : std::string("немає даних"); };
    std::cout << "  Загальна кількість подій:              " << s.totalEvents << '\n'
              << "  Загальна кількість реєстрацій:         " << s.totalRegistrations << '\n'
              << "  Зареєстровано учасників (підтверджено): " << s.totalParticipants << '\n'
              << "  Середня кількість учасників на подію:  "
              << opt(s.averageParticipantsPerEvent, [](double v) { return console::fixed(v, 2); }) << '\n'
              << "  Вартість участі: середня " << opt(s.averagePrice, money) << ", мін. " << opt(s.minPrice, money)
              << ", макс. " << opt(s.maxPrice, money) << '\n';
    std::cout << "\n  Кількість подій за категоріями:\n";
    for (const auto& [category, count] : s.eventsByCategory) std::cout << "    " << pad(category, 24) << count << '\n';
    std::cout << "\n  Кількість подій за станами:\n";
    for (const auto& [status, count] : s.eventsByStatus) std::cout << "    " << pad(status, 24) << count << '\n';
    std::cout << "\n  Кількість реєстрацій за статусами:\n";
    for (const auto& [status, count] : s.registrationsByStatus) std::cout << "    " << pad(status, 24) << count << '\n';
}

void ConsoleApp::printPopularity(const PopularityReport& r) const {
    console::title("Звіт 2. Популярність та завантаженість подій");
    auto row = [](const EventLoad& l) {
        std::cout << "    " << pad(clip(l.title, 34), 36) << pad(clip(l.category, 12), 13)
                  << pad(std::to_string(l.confirmed) + "/" + std::to_string(l.capacity), 9) << pad(percent(l.fillRate), 9)
                  << pad(percent(l.demandRate), 9) << money(l.revenue) << '\n';
    };
    auto header = [] {
        std::cout << "    " << pad("Подія", 36) << pad("Категорія", 13) << pad("Учасн.", 9) << pad("Запов.", 9)
                  << pad("Попит", 9) << "Дохід\n";
    };
    std::cout << "\n  Події з найбільшою кількістю учасників (топ-" << r.topByParticipants.size() << "):\n";
    header();
    for (const auto& l : r.topByParticipants) row(l);

    std::cout << "\n  Усі події за рівнем заповненості:\n";
    header();
    for (const auto& l : r.sortedByFillRate) row(l);

    std::cout << "\n  Подія з найвищим попитом: ";
    if (r.highestDemand) {
        std::cout << "«" << r.highestDemand->title << "» — попит " << percent(r.highestDemand->demandRate)
                  << " (підтверджені + очікують / місткість)\n";
    } else {
        std::cout << "немає даних\n";
    }
    std::cout << "  Події з високим попитом (≥ 80%): " << r.highDemandEvents.size() << '\n';
    for (const auto& l : r.highDemandEvents) std::cout << "    • " << l.title << " — " << percent(l.demandRate) << '\n';

    std::cout << "\n  Реєстрації за категоріями подій:\n"
              << "    " << pad("Категорія", 16) << pad("Подій", 7) << pad("Реєстр.", 9) << pad("Сер. запов.", 13) << "Дохід\n";
    for (const auto& c : r.byCategory) {
        std::cout << "    " << pad(c.category, 16) << pad(std::to_string(c.eventCount), 7)
                  << pad(std::to_string(c.registrations), 9) << pad(percent(c.averageFillRate), 13) << money(c.revenue)
                  << '\n';
    }
    std::cout << "\n  Загальний дохід від підтверджених реєстрацій: " << money(r.totalRevenue) << '\n'
              << "  Середній дохід на подію: "
              << (r.averageRevenuePerEvent ? money(*r.averageRevenuePerEvent) : std::string("немає даних")) << '\n';
}

void ConsoleApp::printDynamics(const RegistrationDynamics& r) const {
    console::title("Звіт 3. Динаміка реєстрацій за місяцями (додатковий)");
    if (r.months.empty()) {
        console::info("(реєстрацій немає)");
        return;
    }
    std::cout << "    " << pad("Місяць", 10) << pad("Реєстр.", 9) << pad("Скасов.", 9) << "Дохід\n";
    for (const auto& m : r.months) {
        std::cout << "    " << pad(m.month, 10) << pad(std::to_string(m.registrations), 9)
                  << pad(std::to_string(m.cancelled), 9) << money(m.revenue) << '\n';
    }
    if (r.peakMonth) {
        std::cout << "\n  Пік активності: " << r.peakMonth->month << " (" << r.peakMonth->registrations << " реєстрацій)\n";
    }
    if (r.cancellationRate) {
        std::cout << "  Частка скасованих реєстрацій: " << percent(*r.cancellationRate) << '\n';
    }
    if (r.averageDaysBeforeEvent) {
        std::cout << "  У середньому реєструються за " << console::fixed(*r.averageDaysBeforeEvent, 1)
                  << " дн. до події\n";
    }
    std::cout << "\n  Структура учасників за категоріями:\n";
    for (const auto& [category, count] : r.byParticipantCategory) {
        std::cout << "    " << pad(category, 22) << count << '\n';
    }
}

void ConsoleApp::printPricingComparison() const {
    // Однакові вхідні дані — різні алгоритми (поліморфізм через спільний інтерфейс)
    const auto eventDay = date::today() + std::chrono::days{40};
    struct Scenario {
        std::string label;
        ParticipantCategory category;
        int daysBefore;
    };
    const std::array scenarios{
        Scenario{"Студент, за 40 днів", ParticipantCategory::Student, 40},
        Scenario{"Звичайний, за 20 днів", ParticipantCategory::Regular, 20},
        Scenario{"Звичайний, за 1 день", ParticipantCategory::Regular, 1},
        Scenario{"Гість, за 5 днів", ParticipantCategory::Guest, 5},
    };
    std::array<std::unique_ptr<IPricingStrategy>, 3> strategies{makePricingStrategy(PricingKind::Base),
                                                                makePricingStrategy(PricingKind::Category),
                                                                makePricingStrategy(PricingKind::Dynamic)};
    std::cout << "  Порівняння стратегій для тарифу 1000.00 грн:\n    " << pad("Сценарій", 26);
    for (const auto& s : strategies) std::cout << pad(s->name(), 16);
    std::cout << '\n';
    for (const auto& sc : scenarios) {
        std::cout << "    " << pad(sc.label, 26);
        const PricingContext ctx{1000.0, sc.category, eventDay - std::chrono::days{sc.daysBefore}, eventDay};
        for (const auto& s : strategies) std::cout << pad(money(s->calculate(ctx)), 16);
        std::cout << '\n';
    }
}

// ============================================================ демонстрація
int ConsoleApp::runDemo() {
    std::cout << "\n████ ДЕМОНСТРАЦІЙНИЙ СЦЕНАРІЙ (тимчасова БД у пам'яті) ████\n";
    try {
        ConsoleApp demoApp(":memory:");
        demoApp.demo();
    } catch (const AppException& e) {
        console::error(std::string("демонстрацію перервано: ") + e.what());
        return 1;
    }
    std::cout << "\n████ ДЕМОНСТРАЦІЮ ЗАВЕРШЕНО ████\n";
    return 0;
}

void ConsoleApp::demo() {
    const auto inDays = [](int d) { return date::format(date::today() + std::chrono::days{d}); };

    // ---------------------------------------------------------------- 1
    console::title("1. Створення подій (Repository + ORM)");
    auto conf = events_.createEvent({"Демо-конференція C++", "Конференція", "Демонстраційна подія", inDays(40),
                                     "Київ", 2, 1000.0});
    auto workshop = events_.createEvent({"Демо-воркшоп з SQLite", "Воркшоп", "Друга подія", inDays(10), "Львів", 10,
                                         400.0});
    printEvents(events_.listEvents());

    // ---------------------------------------------------------------- 2
    console::title("2. Патерн State — життєвий цикл події");
    step("Відкриваємо реєстрацію на «" + conf.title + "» (Чернетка → Реєстрацію відкрито)");
    conf = events_.openRegistration(conf.id);
    console::success("стан: " + toDisplay(conf.statusValue()));
    expectFailure("Спроба завершити подію, яка ще не почалася", [&] { events_.completeEvent(conf.id); });
    expectFailure("Спроба розпочати подію з чернетки", [&] { events_.startEvent(workshop.id); });

    // ---------------------------------------------------------------- 3
    console::title("3. Бізнес-правило 1 — реєстрація лише при відкритій реєстрації");
    expectFailure("Реєстрація на «" + workshop.title + "» (стан «Чернетка»)", [&] {
        registrations_.registerParticipant({workshop.id, "Петро Іваненко", "petro@example.com"});
    });
    step("Реєстрація на «" + conf.title + "» (стан «Реєстрацію відкрито»)");
    auto olena = registrations_.registerParticipant(
        {conf.id, "Олена Коваленко", "olena@example.com", ParticipantCategory::Student, inDays(0)});
    console::success("реєстрація ID=" + std::to_string(olena.id) + ", статус: " + toDisplay(olena.statusValue()));

    // ---------------------------------------------------------------- 4
    console::title("4. Бізнес-правило 3 — одна активна реєстрація учасника на подію");
    expectFailure("Повторна реєстрація того ж контакту (інший регістр: OLENA@example.com)", [&] {
        registrations_.registerParticipant({conf.id, "Олена Коваленко", "  OLENA@example.com "});
    });

    // ---------------------------------------------------------------- 5
    console::title("5. Бізнес-правило 2 — місткість події (2 місця)");
    auto andriy = registrations_.registerParticipant({conf.id, "Андрій Шевченко", "andriy@example.com"});
    console::success("Андрій підтверджений, вільних місць: " + std::to_string(registrations_.availableSeats(conf.id)));
    expectFailure("Третій учасник з негайним підтвердженням", [&] {
        registrations_.registerParticipant({conf.id, "Марія Бондаренко", "maria@example.com"});
    });
    step("Марія реєструється без підтвердження (лист очікування)");
    auto maria = registrations_.registerParticipant(
        {conf.id, "Марія Бондаренко", "maria@example.com", ParticipantCategory::Regular, std::nullopt, false});
    console::success("статус Марії: " + toDisplay(maria.statusValue()));
    expectFailure("Підтвердження Марії при заповненій події", [&] { registrations_.confirmRegistration(maria.id); });
    step("Андрій скасовує реєстрацію → звільняється місце → Марію підтверджено");
    registrations_.cancelRegistration(andriy.id);
    maria = registrations_.confirmRegistration(maria.id);
    console::success("статус Марії: " + toDisplay(maria.statusValue()));
    step("Після скасування Андрій знову може зареєструватися (правило 3 — враховуються лише активні)");
    auto andriy2 = registrations_.registerParticipant(
        {conf.id, "Андрій Шевченко", "andriy@example.com", ParticipantCategory::Regular, std::nullopt, false});
    console::success("нова реєстрація Андрія ID=" + std::to_string(andriy2.id) + " (" +
                     toDisplay(andriy2.statusValue()) + ")");
    printRegistrations(registrationRepo_->findByEvent(conf.id));

    // ---------------------------------------------------------------- 6
    console::title("6. Патерн Strategy — розрахунок вартості участі");
    printPricingComparison();
    step("Заміна стратегії під час виконання та реєстрація на «" + workshop.title + "»");
    events_.openRegistration(workshop.id);
    for (auto kind : {PricingKind::Base, PricingKind::Category, PricingKind::Dynamic}) {
        registrations_.setPricingStrategy(makePricingStrategy(kind));
        const auto contact = "student" + std::to_string(static_cast<int>(kind)) + "@example.com";
        auto r = registrations_.registerParticipant(
            {workshop.id, "Студент " + std::to_string(static_cast<int>(kind) + 1), contact,
             ParticipantCategory::Student, inDays(-10)});
        std::cout << "    стратегія " << pad("«" + registrations_.pricingStrategy().name() + "»", 15)
                  << " → до сплати " << money(r.paidAmount) << '\n';
    }
    registrations_.setPricingStrategy(makePricingStrategy(PricingKind::Base));

    // ---------------------------------------------------------------- 7
    console::title("7. Транзакція скасування події — COMMIT");
    step("Скасовуємо «" + workshop.title + "» разом з усіма активними реєстраціями");
    const auto commitResult = events_.cancelEvent(workshop.id);
    console::success("скасовано реєстрацій: " + std::to_string(commitResult.cancelledRegistrations) +
                     ", до повернення: " + money(commitResult.refundAmount));
    printRegistrations(registrationRepo_->findByEvent(workshop.id));

    console::title("8. Транзакція скасування події — ROLLBACK");
    events_.closeRegistration(conf.id);
    events_.startEvent(conf.id);
    const int confirmedBefore = registrations_.confirmedCount(conf.id);
    step("Подія «" + conf.title + "» вже триває; підтверджених реєстрацій: " + std::to_string(confirmedBefore));
    step("Транзакція спочатку скасовує реєстрації, а потім змінює стан події —");
    step("перехід «Триває → Скасовано» недопустимий, тому всі зміни відкочуються");
    expectFailure("Скасування події, що триває", [&] { events_.cancelEvent(conf.id); });
    const int confirmedAfter = registrations_.confirmedCount(conf.id);
    console::success("підтверджених реєстрацій після ROLLBACK: " + std::to_string(confirmedAfter) +
                     (confirmedAfter == confirmedBefore ? " — БД не змінилася" : " — ПОМИЛКА ЦІЛІСНОСТІ!"));
    console::success("стан події: " + toDisplay(events_.getEvent(conf.id).statusValue()));

    // ---------------------------------------------------------------- 9
    console::title("9. Ієрархія виключень: предметна область vs зберігання даних");
    expectFailure("Пошук неіснуючої події (ID=999)", [&] { (void)events_.getEvent(999); });
    expectFailure("Створення події з від'ємною ціною через сервіс (валідація)", [&] {
        events_.createEvent({"Помилкова", "Мітап", "", inDays(5), "Київ", 10, -50.0});
    });
    expectFailure("Прямий запис у репозиторій події з місткістю 0 (CHECK-обмеження БД)", [&] {
        Event bad{0, "Без місць", "Мітап", "", inDays(5), "Київ", 0, 10.0, toCode(EventStatus::Draft)};
        eventRepo_->add(bad);
    });
    expectFailure("Реєстрація з посиланням на неіснуючу подію (FOREIGN KEY)", [&] {
        Registration orphan{0, 4242, "Нікто", "x@example.com", inDays(0), "Pending", "Regular", 0.0};
        registrationRepo_->add(orphan);
    });
    expectFailure("Неіснуючий шлях до файлу БД", [] { Database broken("Z:/немає/такої/теки/db.sqlite"); });

    // ---------------------------------------------------------------- 10
    console::title("10. Аналітичні звіти (std::ranges) на демонстраційних даних");
    step("Порожня вибірка → std::optional без значення:");
    {
        auto emptyDb = std::make_shared<Database>(":memory:");
        emptyDb->initSchema();
        ReportService emptyReports(std::make_shared<SqliteEventRepository>(emptyDb),
                                   std::make_shared<SqliteRegistrationRepository>(emptyDb));
        const auto stats = emptyReports.descriptiveStatistics();
        std::cout << "    середня кількість учасників: "
                  << (stats.averageParticipantsPerEvent ? console::fixed(*stats.averageParticipantsPerEvent)
                                                        : std::string("немає даних (std::nullopt)"))
                  << '\n';
    }
    db_->setTransactionListener(nullptr);
    db_->clearAll();
    const auto summary = seedSampleData(events_, registrations_);
    step("Завантажено демо-дані: подій " + std::to_string(summary.events) + ", реєстрацій " +
         std::to_string(summary.registrations));
    printEvents(events_.listEvents());
    printDescriptive(reports_.descriptiveStatistics());
    printPopularity(reports_.popularity());
    printDynamics(reports_.registrationDynamics());
}

} // namespace app
