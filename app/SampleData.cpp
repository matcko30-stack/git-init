#include "SampleData.h"

#include "eventmgr/common/DateUtils.h"

#include <array>
#include <string>

namespace app {

using namespace eventmgr;

namespace {

constexpr std::array kNames{
    "Олена Коваленко",  "Андрій Шевченко", "Марія Бондаренко", "Іван Ткаченко",   "Наталія Кравченко",
    "Олег Мельник",     "Юлія Поліщук",    "Дмитро Савченко",  "Ірина Руденко",   "Тарас Бойко",
    "Катерина Лисенко", "Максим Мороз",    "Софія Павленко",   "Богдан Гнатюк",   "Анна Козак",
    "Віктор Литвин",    "Христина Марчук", "Роман Захарченко", "Оксана Онищенко", "Сергій Кузьмenко",
};

std::string dayOffset(int days) { return date::format(date::today() + std::chrono::days{days}); }

class Seeder {
public:
    Seeder(EventService& events, RegistrationService& registrations)
        : events_(events), registrations_(registrations) {}

    Event create(const char* title, const char* category, const char* description, int dayFromToday,
                 const char* location, int capacity, double price) {
        ++summary.events;
        return events_.createEvent(
            EventDraft{title, category, description, dayOffset(dayFromToday), location, capacity, price});
    }

    // Реєстрація count учасників; daysBeforeEvent — коли саме реєструвалися
    void registerMany(const Event& event, int count, int eventDayFromToday, int firstDaysBefore, int step,
                      bool confirm = true) {
        for (int i = 0; i < count; ++i) {
            const auto category = static_cast<ParticipantCategory>(nameIndex_ % 3);
            const std::string name = kNames[nameIndex_ % kNames.size()];
            const std::string contact = "user" + std::to_string(++contactIndex_) + "@example.com";
            ++nameIndex_;
            registrations_.registerParticipant(
                RegistrationRequest{event.id, name, contact, category,
                                    dayOffset(eventDayFromToday - (firstDaysBefore - i * step)), confirm});
            ++summary.registrations;
        }
    }

    SeedSummary summary;

private:
    EventService& events_;
    RegistrationService& registrations_;
    std::size_t nameIndex_ = 0;
    int contactIndex_ = 0;
};

} // namespace

SeedSummary seedSampleData(EventService& events, RegistrationService& registrations) {
    Seeder seed(events, registrations);

    // 1. Мітап — реєстрація відкрита, динамічне ціноутворення
    registrations.setPricingStrategy(std::make_unique<DynamicPricingStrategy>());
    auto meetup = seed.create("C++ Meetup Kyiv", "Мітап", "Доповіді про C++20/23 та нетворкінг", 45,
                              "Київ, UNIT.City", 30, 200.0);
    events.openRegistration(meetup.id);
    seed.registerMany(meetup, 8, 45, 60, 2);
    seed.registerMany(meetup, 2, 45, 46, 1, false);

    // 2. Конференція — високий попит, майже заповнена
    auto conf = seed.create("DevOps Ukraine 2026", "Конференція", "Дводенна конференція з DevOps та SRE", 20,
                            "Львів, Арена", 10, 1500.0);
    events.openRegistration(conf.id);
    seed.registerMany(conf, 9, 20, 50, 3);
    seed.registerMany(conf, 3, 20, 22, 1, false);

    // 3. Воркшоп — місця вичерпано, реєстрацію закрито; категорійна стратегія
    registrations.setPricingStrategy(std::make_unique<CategoryPricingStrategy>());
    auto python = seed.create("Воркшоп з Python для аналітики", "Воркшоп", "Практика з pandas і matplotlib", 5,
                              "Харків, Hub", 5, 600.0);
    events.openRegistration(python.id);
    seed.registerMany(python, 5, 5, 25, 3);
    events.closeRegistration(python.id);

    // 4. Концерт — вже завершився
    registrations.setPricingStrategy(std::make_unique<BasePricingStrategy>());
    auto concert = seed.create("Вечір класичної музики", "Концерт", "Камерний оркестр, твори Лисенка", -30,
                               "Одеса, Філармонія", 20, 350.0);
    events.openRegistration(concert.id);
    seed.registerMany(concert, 12, -30, 40, 3);
    events.closeRegistration(concert.id);
    events.startEvent(concert.id);
    events.completeEvent(concert.id);

    // 5. Воркшоп, що триває сьогодні
    registrations.setPricingStrategy(std::make_unique<CategoryPricingStrategy>());
    auto ux = seed.create("UX-дизайн: від ідеї до прототипу", "Воркшоп", "Інтенсив у Figma", 0, "Київ, Creative Hub",
                          15, 450.0);
    events.openRegistration(ux.id);
    seed.registerMany(ux, 10, 0, 30, 3);
    events.closeRegistration(ux.id);
    events.startEvent(ux.id);

    // 6. Хакатон — чернетка, реєстрацію ще не відкрито
    seed.create("AI Weekend Hackathon", "Хакатон", "48 годин командної розробки з ШІ", 60, "Дніпро, Platforma",
                50, 0.0);

    // 7. Семінар — скасовано (транзакційно разом з реєстраціями)
    registrations.setPricingStrategy(std::make_unique<DynamicPricingStrategy>());
    auto security = seed.create("Семінар з кібербезпеки", "Семінар", "Захист вебзастосунків, OWASP Top 10", 15,
                                "Онлайн", 25, 300.0);
    events.openRegistration(security.id);
    seed.registerMany(security, 4, 15, 35, 6);
    events.cancelEvent(security.id);

    // 8. Ще один мітап — реєстрацію відкрито нещодавно
    auto qa = seed.create("QA Meetup: автоматизація тестування", "Мітап", "GoogleTest, Playwright, CI", 30,
                          "Київ, Ciklum", 40, 150.0);
    events.openRegistration(qa.id);
    seed.registerMany(qa, 6, 30, 40, 2);

    registrations.setPricingStrategy(std::make_unique<BasePricingStrategy>());
    return seed.summary;
}

} // namespace app
