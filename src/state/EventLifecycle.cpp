#include "eventmgr/state/EventLifecycle.h"

#include "eventmgr/common/Exceptions.h"

#include <algorithm>

namespace eventmgr {

std::string toDisplay(EventAction action) {
    switch (action) {
    case EventAction::OpenRegistration: return "Відкрити реєстрацію";
    case EventAction::CloseRegistration: return "Закрити реєстрацію";
    case EventAction::Start: return "Розпочати подію";
    case EventAction::Complete: return "Завершити подію";
    case EventAction::Cancel: return "Скасувати подію";
    }
    return "Невідома дія";
}

// ------------------------------------------------------------ EventState
std::string EventState::name() const { return toDisplay(status()); }

void EventState::reject(EventAction action) const {
    throw InvalidStateTransitionException(name(), toDisplay(action));
}

std::unique_ptr<EventState> EventState::openRegistration() const { reject(EventAction::OpenRegistration); }
std::unique_ptr<EventState> EventState::closeRegistration() const { reject(EventAction::CloseRegistration); }
std::unique_ptr<EventState> EventState::start() const { reject(EventAction::Start); }
std::unique_ptr<EventState> EventState::complete() const { reject(EventAction::Complete); }
std::unique_ptr<EventState> EventState::cancel() const { reject(EventAction::Cancel); }

std::unique_ptr<EventState> EventState::create(EventStatus status) {
    switch (status) {
    case EventStatus::Draft: return std::make_unique<DraftState>();
    case EventStatus::RegistrationOpen: return std::make_unique<RegistrationOpenState>();
    case EventStatus::RegistrationClosed: return std::make_unique<RegistrationClosedState>();
    case EventStatus::InProgress: return std::make_unique<InProgressState>();
    case EventStatus::Completed: return std::make_unique<CompletedState>();
    case EventStatus::Cancelled: return std::make_unique<CancelledState>();
    }
    throw DomainException("невідомий стан події");
}

// ------------------------------------------------------------ Draft
std::unique_ptr<EventState> DraftState::openRegistration() const {
    return std::make_unique<RegistrationOpenState>();
}
std::unique_ptr<EventState> DraftState::cancel() const { return std::make_unique<CancelledState>(); }
std::vector<EventAction> DraftState::allowedActions() const {
    return {EventAction::OpenRegistration, EventAction::Cancel};
}

// ------------------------------------------------------------ RegistrationOpen
std::unique_ptr<EventState> RegistrationOpenState::closeRegistration() const {
    return std::make_unique<RegistrationClosedState>();
}
std::unique_ptr<EventState> RegistrationOpenState::cancel() const { return std::make_unique<CancelledState>(); }
std::vector<EventAction> RegistrationOpenState::allowedActions() const {
    return {EventAction::CloseRegistration, EventAction::Cancel};
}

// ------------------------------------------------------------ RegistrationClosed
std::unique_ptr<EventState> RegistrationClosedState::openRegistration() const {
    return std::make_unique<RegistrationOpenState>();
}
std::unique_ptr<EventState> RegistrationClosedState::start() const { return std::make_unique<InProgressState>(); }
std::unique_ptr<EventState> RegistrationClosedState::cancel() const { return std::make_unique<CancelledState>(); }
std::vector<EventAction> RegistrationClosedState::allowedActions() const {
    return {EventAction::OpenRegistration, EventAction::Start, EventAction::Cancel};
}

// ------------------------------------------------------------ InProgress
std::unique_ptr<EventState> InProgressState::complete() const { return std::make_unique<CompletedState>(); }
std::vector<EventAction> InProgressState::allowedActions() const { return {EventAction::Complete}; }

// ------------------------------------------------------------ EventLifecycle
EventLifecycle::EventLifecycle(Event& event) : event_(event), state_(EventState::create(event.statusValue())) {}

void EventLifecycle::transitionTo(std::unique_ptr<EventState> next) {
    state_ = std::move(next);
    event_.setStatus(state_->status());
}

void EventLifecycle::openRegistration() { transitionTo(state_->openRegistration()); }
void EventLifecycle::closeRegistration() { transitionTo(state_->closeRegistration()); }
void EventLifecycle::start() { transitionTo(state_->start()); }
void EventLifecycle::complete() { transitionTo(state_->complete()); }
void EventLifecycle::cancel() { transitionTo(state_->cancel()); }

void EventLifecycle::apply(EventAction action) {
    switch (action) {
    case EventAction::OpenRegistration: openRegistration(); return;
    case EventAction::CloseRegistration: closeRegistration(); return;
    case EventAction::Start: start(); return;
    case EventAction::Complete: complete(); return;
    case EventAction::Cancel: cancel(); return;
    }
}

EventStatus EventLifecycle::status() const { return state_->status(); }
std::string EventLifecycle::stateName() const { return state_->name(); }
bool EventLifecycle::canRegister() const { return state_->canRegister(); }

bool EventLifecycle::isAllowed(EventAction action) const {
    const auto actions = state_->allowedActions();
    return std::ranges::find(actions, action) != actions.end();
}

std::vector<EventAction> EventLifecycle::allowedActions() const { return state_->allowedActions(); }

} // namespace eventmgr
