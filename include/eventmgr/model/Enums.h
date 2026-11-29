#pragma once
// Перелічення предметної області та їх перетворення в рядки.
// У БД значення зберігаються як TEXT (код англійською), а користувачу
// показуються українською назвою.

#include <optional>
#include <string>
#include <string_view>

namespace eventmgr {

// Стани життєвого циклу події (патерн State)
enum class EventStatus {
    Draft,              // подію створено, реєстрацію ще не відкрито
    RegistrationOpen,   // реєстрація відкрита
    RegistrationClosed, // реєстрацію завершено
    InProgress,         // подія триває
    Completed,          // подію завершено
    Cancelled           // подію скасовано
};

// Статус окремої реєстрації учасника
enum class RegistrationStatus {
    Pending,   // очікує підтвердження
    Confirmed, // підтверджена (займає місце)
    Cancelled  // скасована
};

// Категорія учасника (для категорійної стратегії ціноутворення)
enum class ParticipantCategory {
    Regular, // звичайний учасник
    Student, // студент
    Guest    // запрошений гість
};

// Код для зберігання в БД
[[nodiscard]] std::string toCode(EventStatus status);
[[nodiscard]] std::string toCode(RegistrationStatus status);
[[nodiscard]] std::string toCode(ParticipantCategory category);

// Назва українською для виводу
[[nodiscard]] std::string toDisplay(EventStatus status);
[[nodiscard]] std::string toDisplay(RegistrationStatus status);
[[nodiscard]] std::string toDisplay(ParticipantCategory category);

// Розбір коду з БД (std::nullopt — невідомий код)
[[nodiscard]] std::optional<EventStatus> eventStatusFromCode(std::string_view code);
[[nodiscard]] std::optional<RegistrationStatus> registrationStatusFromCode(std::string_view code);
[[nodiscard]] std::optional<ParticipantCategory> participantCategoryFromCode(std::string_view code);

// Активна реєстрація — та, що не скасована (правило 3)
[[nodiscard]] bool isActive(RegistrationStatus status);

} // namespace eventmgr
