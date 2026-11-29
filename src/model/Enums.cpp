#include "eventmgr/model/Enums.h"

#include <array>
#include <utility>

namespace eventmgr {

namespace {

struct EventStatusInfo {
    EventStatus value;
    std::string_view code;
    std::string_view display;
};

constexpr std::array kEventStatuses{
    EventStatusInfo{EventStatus::Draft, "Draft", "Чернетка"},
    EventStatusInfo{EventStatus::RegistrationOpen, "RegistrationOpen", "Реєстрацію відкрито"},
    EventStatusInfo{EventStatus::RegistrationClosed, "RegistrationClosed", "Реєстрацію закрито"},
    EventStatusInfo{EventStatus::InProgress, "InProgress", "Триває"},
    EventStatusInfo{EventStatus::Completed, "Completed", "Завершено"},
    EventStatusInfo{EventStatus::Cancelled, "Cancelled", "Скасовано"},
};

struct RegistrationStatusInfo {
    RegistrationStatus value;
    std::string_view code;
    std::string_view display;
};

constexpr std::array kRegistrationStatuses{
    RegistrationStatusInfo{RegistrationStatus::Pending, "Pending", "Очікує підтвердження"},
    RegistrationStatusInfo{RegistrationStatus::Confirmed, "Confirmed", "Підтверджено"},
    RegistrationStatusInfo{RegistrationStatus::Cancelled, "Cancelled", "Скасовано"},
};

struct CategoryInfo {
    ParticipantCategory value;
    std::string_view code;
    std::string_view display;
};

constexpr std::array kCategories{
    CategoryInfo{ParticipantCategory::Regular, "Regular", "Звичайний учасник"},
    CategoryInfo{ParticipantCategory::Student, "Student", "Студент"},
    CategoryInfo{ParticipantCategory::Guest, "Guest", "Запрошений гість"},
};

template <typename Table, typename Value>
const auto& findByValue(const Table& table, Value value) {
    for (const auto& item : table) {
        if (item.value == value) {
            return item;
        }
    }
    return table.front();
}

template <typename Table>
auto findByCode(const Table& table, std::string_view code)
    -> std::optional<decltype(table.front().value)> {
    for (const auto& item : table) {
        if (item.code == code) {
            return item.value;
        }
    }
    return std::nullopt;
}

} // namespace

std::string toCode(EventStatus status) { return std::string(findByValue(kEventStatuses, status).code); }
std::string toCode(RegistrationStatus status) {
    return std::string(findByValue(kRegistrationStatuses, status).code);
}
std::string toCode(ParticipantCategory category) {
    return std::string(findByValue(kCategories, category).code);
}

std::string toDisplay(EventStatus status) {
    return std::string(findByValue(kEventStatuses, status).display);
}
std::string toDisplay(RegistrationStatus status) {
    return std::string(findByValue(kRegistrationStatuses, status).display);
}
std::string toDisplay(ParticipantCategory category) {
    return std::string(findByValue(kCategories, category).display);
}

std::optional<EventStatus> eventStatusFromCode(std::string_view code) {
    return findByCode(kEventStatuses, code);
}
std::optional<RegistrationStatus> registrationStatusFromCode(std::string_view code) {
    return findByCode(kRegistrationStatuses, code);
}
std::optional<ParticipantCategory> participantCategoryFromCode(std::string_view code) {
    return findByCode(kCategories, code);
}

bool isActive(RegistrationStatus status) { return status != RegistrationStatus::Cancelled; }

} // namespace eventmgr
