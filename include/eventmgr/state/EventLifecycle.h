#pragma once
// Патерн State: життєвий цикл події.
//
// Кожен стан — окремий клас, який сам «знає», які дії в ньому допустимі
// і в який стан вони переводять подію. Недопустима дія генерує
// InvalidStateTransitionException.
//
//   Стан                 | Допустимі дії → новий стан
//   ---------------------+------------------------------------------------------
//   Draft                | OpenRegistration → RegistrationOpen; Cancel → Cancelled
//   RegistrationOpen     | CloseRegistration → RegistrationClosed; Cancel → Cancelled
//   RegistrationClosed   | OpenRegistration → RegistrationOpen (повторне відкриття);
//                        | Start → InProgress; Cancel → Cancelled
//   InProgress           | Complete → Completed
//   Completed, Cancelled | — (кінцеві стани)
//
// Completed і Cancelled — кінцеві стани (повторна активація неможлива).

#include "eventmgr/model/Enums.h"
#include "eventmgr/model/Event.h"

#include <memory>
#include <string>
#include <vector>

namespace eventmgr {

// Дії, що змінюють стан події
enum class EventAction { OpenRegistration, CloseRegistration, Start, Complete, Cancel };

[[nodiscard]] std::string toDisplay(EventAction action);

// Абстрактний стан
class EventState {
public:
    virtual ~EventState() = default;

    [[nodiscard]] virtual EventStatus status() const = 0;
    [[nodiscard]] std::string name() const;

    // Чи можна реєструвати учасників (бізнес-правило 1)
    [[nodiscard]] virtual bool canRegister() const { return false; }

    // Переходи. За замовчуванням — недопустимі (генерують виключення).
    [[nodiscard]] virtual std::unique_ptr<EventState> openRegistration() const;
    [[nodiscard]] virtual std::unique_ptr<EventState> closeRegistration() const;
    [[nodiscard]] virtual std::unique_ptr<EventState> start() const;
    [[nodiscard]] virtual std::unique_ptr<EventState> complete() const;
    [[nodiscard]] virtual std::unique_ptr<EventState> cancel() const;

    // Перелік дій, допустимих у цьому стані (для меню)
    [[nodiscard]] virtual std::vector<EventAction> allowedActions() const = 0;

    // Фабрика стану за збереженим у БД статусом
    [[nodiscard]] static std::unique_ptr<EventState> create(EventStatus status);

protected:
    [[noreturn]] void reject(EventAction action) const;
};

class DraftState final : public EventState {
public:
    [[nodiscard]] EventStatus status() const override { return EventStatus::Draft; }
    [[nodiscard]] std::unique_ptr<EventState> openRegistration() const override;
    [[nodiscard]] std::unique_ptr<EventState> cancel() const override;
    [[nodiscard]] std::vector<EventAction> allowedActions() const override;
};

class RegistrationOpenState final : public EventState {
public:
    [[nodiscard]] EventStatus status() const override { return EventStatus::RegistrationOpen; }
    [[nodiscard]] bool canRegister() const override { return true; }
    [[nodiscard]] std::unique_ptr<EventState> closeRegistration() const override;
    [[nodiscard]] std::unique_ptr<EventState> cancel() const override;
    [[nodiscard]] std::vector<EventAction> allowedActions() const override;
};

class RegistrationClosedState final : public EventState {
public:
    [[nodiscard]] EventStatus status() const override { return EventStatus::RegistrationClosed; }
    [[nodiscard]] std::unique_ptr<EventState> openRegistration() const override; // повторне відкриття
    [[nodiscard]] std::unique_ptr<EventState> start() const override;
    [[nodiscard]] std::unique_ptr<EventState> cancel() const override;
    [[nodiscard]] std::vector<EventAction> allowedActions() const override;
};

class InProgressState final : public EventState {
public:
    [[nodiscard]] EventStatus status() const override { return EventStatus::InProgress; }
    [[nodiscard]] std::unique_ptr<EventState> complete() const override;
    [[nodiscard]] std::vector<EventAction> allowedActions() const override;
};

class CompletedState final : public EventState {
public:
    [[nodiscard]] EventStatus status() const override { return EventStatus::Completed; }
    [[nodiscard]] std::vector<EventAction> allowedActions() const override { return {}; }
};

class CancelledState final : public EventState {
public:
    [[nodiscard]] EventStatus status() const override { return EventStatus::Cancelled; }
    [[nodiscard]] std::vector<EventAction> allowedActions() const override { return {}; }
};

// Контекст патерну State: обгортка над подією, що делегує переходи
// поточному об'єкту стану та синхронізує поле Event::status.
class EventLifecycle {
public:
    explicit EventLifecycle(Event& event);

    void openRegistration();
    void closeRegistration();
    void start();
    void complete();
    void cancel();
    void apply(EventAction action);

    [[nodiscard]] EventStatus status() const;
    [[nodiscard]] std::string stateName() const;
    [[nodiscard]] bool canRegister() const;
    [[nodiscard]] bool isAllowed(EventAction action) const;
    [[nodiscard]] std::vector<EventAction> allowedActions() const;

private:
    void transitionTo(std::unique_ptr<EventState> next);

    Event& event_;
    std::unique_ptr<EventState> state_;
};

} // namespace eventmgr
