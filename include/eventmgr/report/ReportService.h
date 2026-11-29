#pragma once
// Аналітичні звіти. Дані отримуються лише через Repository, обробка
// виконується засобами std::ranges над копіями колекцій — БД не змінюється.
//
//   Звіт 1 (обов'язковий) — описова статистика подій і реєстрацій.
//   Звіт 2 (обов'язковий) — популярність та завантаженість подій.
//   Звіт 3 (додатковий)   — динаміка реєстрацій за місяцями та структура
//                           учасників за категоріями.

#include "eventmgr/db/IEventRepository.h"
#include "eventmgr/db/IRegistrationRepository.h"

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace eventmgr {

// ---------------------------------------------------------------- Звіт 1
struct DescriptiveStatistics {
    std::size_t totalEvents = 0;
    std::map<std::string, std::size_t> eventsByCategory;
    std::map<std::string, std::size_t> eventsByStatus;
    std::size_t totalRegistrations = 0;
    std::size_t totalParticipants = 0; // підтверджені реєстрації
    std::optional<double> averageParticipantsPerEvent; // nullopt — подій немає
    std::map<std::string, std::size_t> registrationsByStatus;
    std::optional<double> averagePrice;
    std::optional<double> minPrice;
    std::optional<double> maxPrice;
};

// ---------------------------------------------------------------- Звіт 2
struct EventLoad {
    int eventId = 0;
    std::string title;
    std::string category;
    std::string status;
    int confirmed = 0;
    int pending = 0;
    int capacity = 0;
    double fillRate = 0.0;   // заповненість: confirmed / capacity
    double demandRate = 0.0; // попит: (confirmed + pending) / capacity
    double revenue = 0.0;    // дохід від підтверджених реєстрацій
};

struct CategoryAnalysis {
    std::string category;
    std::size_t eventCount = 0;
    std::size_t registrations = 0; // активні реєстрації
    double averageFillRate = 0.0;
    double revenue = 0.0;
};

struct PopularityReport {
    std::vector<EventLoad> topByParticipants;  // топ-N за кількістю учасників
    std::vector<EventLoad> sortedByFillRate;   // усі події за спаданням заповненості
    std::optional<EventLoad> highestDemand;    // подія з найвищим попитом
    std::vector<EventLoad> highDemandEvents;   // попит ≥ порогу
    std::vector<CategoryAnalysis> byCategory;  // реєстрації за категоріями подій
    double totalRevenue = 0.0;
    std::optional<double> averageRevenuePerEvent;
};

// ---------------------------------------------------------------- Звіт 3
struct MonthlyActivity {
    std::string month; // РРРР-ММ
    std::size_t registrations = 0;
    std::size_t cancelled = 0;
    double revenue = 0.0;
};

struct RegistrationDynamics {
    std::vector<MonthlyActivity> months;            // у хронологічному порядку
    std::optional<MonthlyActivity> peakMonth;       // місяць з найбільшою кількістю реєстрацій
    std::optional<double> cancellationRate;         // частка скасованих, 0..1
    std::map<std::string, std::size_t> byParticipantCategory;
    std::optional<double> averageDaysBeforeEvent;   // за скільки днів до події реєструються
};

class ReportService {
public:
    ReportService(std::shared_ptr<const IEventRepository> events,
                  std::shared_ptr<const IRegistrationRepository> registrations);

    [[nodiscard]] DescriptiveStatistics descriptiveStatistics() const;

    // topN — розмір рейтингу; demandThreshold — поріг «високого попиту»
    [[nodiscard]] PopularityReport popularity(std::size_t topN = 3, double demandThreshold = 0.8) const;

    [[nodiscard]] RegistrationDynamics registrationDynamics() const;

    // Завантаженість однієї події (nullopt — подію не знайдено)
    [[nodiscard]] std::optional<EventLoad> eventLoad(int eventId) const;

private:
    [[nodiscard]] std::vector<EventLoad> buildLoads() const;

    std::shared_ptr<const IEventRepository> events_;
    std::shared_ptr<const IRegistrationRepository> registrations_;
};

} // namespace eventmgr
