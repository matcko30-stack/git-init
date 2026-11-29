#include "eventmgr/report/ReportService.h"

#include "eventmgr/common/DateUtils.h"

#include <algorithm>
#include <numeric>
#include <ranges>

namespace eventmgr {

namespace {

namespace rv = std::views;

// Сума значень діапазону (std::accumulate над спільним view)
template <std::ranges::input_range R>
double sum(R&& range) {
    auto common = range | rv::common;
    return std::accumulate(common.begin(), common.end(), 0.0);
}

// Середнє значення; std::nullopt — порожня вибірка
template <std::ranges::input_range R>
std::optional<double> average(R&& range) {
    double total = 0.0;
    std::size_t count = 0;
    for (double value : range) {
        total += value;
        ++count;
    }
    if (count == 0) {
        return std::nullopt;
    }
    return total / static_cast<double>(count);
}

// Підрахунок кількості за ключем (групування)
template <std::ranges::input_range R, typename KeyFn>
std::map<std::string, std::size_t> countBy(R&& range, KeyFn key) {
    std::map<std::string, std::size_t> result;
    std::ranges::for_each(range, [&](const auto& item) { ++result[key(item)]; });
    return result;
}

bool isConfirmed(const Registration& r) { return r.status == toCode(RegistrationStatus::Confirmed); }
bool isPending(const Registration& r) { return r.status == toCode(RegistrationStatus::Pending); }
bool isCancelled(const Registration& r) { return r.status == toCode(RegistrationStatus::Cancelled); }

std::string displayEventStatus(const std::string& code) {
    auto status = eventStatusFromCode(code);
    return status ? toDisplay(*status) : code;
}
std::string displayRegistrationStatus(const std::string& code) {
    auto status = registrationStatusFromCode(code);
    return status ? toDisplay(*status) : code;
}
std::string displayCategory(const std::string& code) {
    auto category = participantCategoryFromCode(code);
    return category ? toDisplay(*category) : code;
}

} // namespace

ReportService::ReportService(std::shared_ptr<const IEventRepository> events,
                             std::shared_ptr<const IRegistrationRepository> registrations)
    : events_(std::move(events)), registrations_(std::move(registrations)) {}

// ============================================================== Звіт 1
DescriptiveStatistics ReportService::descriptiveStatistics() const {
    const auto events = events_->getAll();
    const auto registrations = registrations_->getAll();

    DescriptiveStatistics stats;
    stats.totalEvents = events.size();
    stats.eventsByCategory = countBy(events, [](const Event& e) { return e.category; });
    stats.eventsByStatus = countBy(events, [](const Event& e) { return displayEventStatus(e.status); });
    stats.totalRegistrations = registrations.size();
    stats.totalParticipants = static_cast<std::size_t>(std::ranges::count_if(registrations, isConfirmed));
    stats.registrationsByStatus =
        countBy(registrations, [](const Registration& r) { return displayRegistrationStatus(r.status); });

    if (!events.empty()) {
        stats.averageParticipantsPerEvent =
            static_cast<double>(stats.totalParticipants) / static_cast<double>(events.size());

        auto prices = events | rv::transform(&Event::price);
        stats.averagePrice = average(prices);
        stats.minPrice = std::ranges::min(prices);
        stats.maxPrice = std::ranges::max(prices);
    }
    return stats;
}

// ============================================================== Звіт 2
std::vector<EventLoad> ReportService::buildLoads() const {
    const auto events = events_->getAll();
    const auto registrations = registrations_->getAll();

    // Скасовані події не беруть участі в аналізі популярності
    auto loads = events
               | rv::filter([](const Event& e) { return e.status != toCode(EventStatus::Cancelled); })
               | rv::transform([&](const Event& e) {
                     auto ofEvent = registrations | rv::filter([&](const Registration& r) { return r.eventId == e.id; });
                     EventLoad load;
                     load.eventId = e.id;
                     load.title = e.title;
                     load.category = e.category;
                     load.status = displayEventStatus(e.status);
                     load.capacity = e.maxParticipants;
                     load.confirmed = static_cast<int>(std::ranges::count_if(ofEvent, isConfirmed));
                     load.pending = static_cast<int>(std::ranges::count_if(ofEvent, isPending));
                     load.fillRate = static_cast<double>(load.confirmed) / e.maxParticipants;
                     load.demandRate = static_cast<double>(load.confirmed + load.pending) / e.maxParticipants;
                     load.revenue = sum(ofEvent | rv::filter(isConfirmed) | rv::transform(&Registration::paidAmount));
                     return load;
                 });
    return {loads.begin(), loads.end()};
}

PopularityReport ReportService::popularity(std::size_t topN, double demandThreshold) const {
    const auto loads = buildLoads();
    PopularityReport report;

    // Події з найбільшою кількістю учасників (сортування за двома ключами)
    auto byParticipants = loads;
    std::ranges::sort(byParticipants, [](const EventLoad& a, const EventLoad& b) {
        return a.confirmed != b.confirmed ? a.confirmed > b.confirmed : a.fillRate > b.fillRate;
    });
    auto top = byParticipants | rv::take(topN);
    report.topByParticipants.assign(top.begin(), top.end());

    // Сортування за рівнем заповненості
    report.sortedByFillRate = loads;
    std::ranges::sort(report.sortedByFillRate, std::ranges::greater{}, &EventLoad::fillRate);

    // Подія з найвищим попитом
    if (!loads.empty()) {
        report.highestDemand = *std::ranges::max_element(loads, {}, &EventLoad::demandRate);
    }
    auto highDemand = loads | rv::filter([demandThreshold](const EventLoad& l) { return l.demandRate >= demandThreshold; });
    report.highDemandEvents.assign(highDemand.begin(), highDemand.end());
    std::ranges::sort(report.highDemandEvents, std::ranges::greater{}, &EventLoad::demandRate);

    // Групування за категоріями подій
    std::map<std::string, std::vector<EventLoad>> groups;
    std::ranges::for_each(loads, [&](const EventLoad& l) { groups[l.category].push_back(l); });
    auto categories = groups | rv::transform([](const auto& entry) {
                          const auto& [category, items] = entry;
                          CategoryAnalysis analysis;
                          analysis.category = category;
                          analysis.eventCount = items.size();
                          analysis.registrations = static_cast<std::size_t>(
                              sum(items | rv::transform([](const EventLoad& l) { return double(l.confirmed + l.pending); })));
                          analysis.averageFillRate = average(items | rv::transform(&EventLoad::fillRate)).value_or(0.0);
                          analysis.revenue = sum(items | rv::transform(&EventLoad::revenue));
                          return analysis;
                      });
    report.byCategory.assign(categories.begin(), categories.end());
    std::ranges::sort(report.byCategory, std::ranges::greater{}, &CategoryAnalysis::registrations);

    // Оцінювання доходу
    report.totalRevenue = sum(loads | rv::transform(&EventLoad::revenue));
    report.averageRevenuePerEvent = average(loads | rv::transform(&EventLoad::revenue));
    return report;
}

std::optional<EventLoad> ReportService::eventLoad(int eventId) const {
    const auto loads = buildLoads();
    auto it = std::ranges::find(loads, eventId, &EventLoad::eventId);
    if (it == loads.end()) {
        return std::nullopt;
    }
    return *it;
}

// ============================================================== Звіт 3
RegistrationDynamics ReportService::registrationDynamics() const {
    const auto registrations = registrations_->getAll();
    const auto events = events_->getAll();
    RegistrationDynamics report;

    // Групування за місяцем реєстрації (std::map впорядковує хронологічно)
    std::map<std::string, MonthlyActivity> byMonth;
    std::ranges::for_each(registrations, [&](const Registration& r) {
        auto& month = byMonth[date::monthKey(r.registrationDate)];
        month.month = date::monthKey(r.registrationDate);
        ++month.registrations;
        if (isCancelled(r)) {
            ++month.cancelled;
        }
        if (isConfirmed(r)) {
            month.revenue += r.paidAmount;
        }
    });
    auto months = byMonth | rv::values;
    report.months.assign(months.begin(), months.end());

    if (!report.months.empty()) {
        report.peakMonth = *std::ranges::max_element(report.months, {}, &MonthlyActivity::registrations);
        report.cancellationRate = static_cast<double>(std::ranges::count_if(registrations, isCancelled)) /
                                  static_cast<double>(registrations.size());
    }

    report.byParticipantCategory =
        countBy(registrations, [](const Registration& r) { return displayCategory(r.participantCategory); });

    // Середня кількість днів між реєстрацією та подією (лише коректні дати)
    auto daysBefore = registrations | rv::transform([&](const Registration& r) -> std::optional<double> {
                          auto event = std::ranges::find(events, r.eventId, &Event::id);
                          if (event == events.end()) {
                              return std::nullopt;
                          }
                          auto regDate = date::tryParse(r.registrationDate);
                          auto evDate = date::tryParse(event->eventDate);
                          if (!regDate || !evDate) {
                              return std::nullopt;
                          }
                          return static_cast<double>(date::daysBetween(*regDate, *evDate));
                      })
                    | rv::filter([](const std::optional<double>& d) { return d.has_value(); })
                    | rv::transform([](const std::optional<double>& d) { return *d; });
    report.averageDaysBeforeEvent = average(daysBefore);
    return report;
}

} // namespace eventmgr
