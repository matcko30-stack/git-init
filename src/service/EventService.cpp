#include "eventmgr/service/EventService.h"

#include "eventmgr/common/DateUtils.h"
#include "eventmgr/common/Exceptions.h"

namespace eventmgr {

namespace {
bool isBlank(const std::string& text) {
    return text.find_first_not_of(" \t\r\n") == std::string::npos;
}

void validateDraft(const EventDraft& draft) {
    if (isBlank(draft.title)) {
        throw ValidationException("назва події не може бути порожньою");
    }
    if (isBlank(draft.category)) {
        throw ValidationException("категорія події не може бути порожньою");
    }
    if (isBlank(draft.location)) {
        throw ValidationException("місце проведення не може бути порожнім");
    }
    (void)date::parse(draft.eventDate); // генерує ValidationException для некоректної дати
    if (draft.maxParticipants <= 0) {
        throw ValidationException("максимальна кількість учасників має бути більшою за 0");
    }
    if (draft.price < 0.0) {
        throw ValidationException("вартість участі не може бути від'ємною");
    }
}
} // namespace

EventService::EventService(std::shared_ptr<Database> db, std::shared_ptr<IEventRepository> events,
                           std::shared_ptr<IRegistrationRepository> registrations)
    : db_(std::move(db)), events_(std::move(events)), registrations_(std::move(registrations)) {}

Event EventService::createEvent(const EventDraft& draft) {
    validateDraft(draft);
    Event event;
    event.title = draft.title;
    event.category = draft.category;
    event.description = draft.description;
    event.eventDate = draft.eventDate;
    event.location = draft.location;
    event.maxParticipants = draft.maxParticipants;
    event.price = draft.price;
    event.setStatus(EventStatus::Draft);
    events_->add(event);
    return event;
}

Event EventService::getEvent(int eventId) const {
    if (auto event = events_->getById(eventId)) {
        return *event;
    }
    throw EntityNotFoundException("Подію", eventId);
}

std::vector<Event> EventService::listEvents() const { return events_->getAll(); }

Event EventService::changeState(int eventId, EventAction action) {
    if (action == EventAction::Cancel) {
        return cancelEvent(eventId).event;
    }
    Event event = getEvent(eventId);
    EventLifecycle lifecycle(event);
    lifecycle.apply(action); // недопустимий перехід → InvalidStateTransitionException
    events_->update(event);
    return event;
}

CancellationResult EventService::cancelEvent(int eventId) {
    CancellationResult result;
    db_->runInTransaction([&] {
        Event event = getEvent(eventId);

        // Крок 1: скасування всіх активних реєстрацій
        for (auto registration : registrations_->findByEvent(eventId)) {
            const auto status = registration.statusValue();
            if (!isActive(status)) {
                continue;
            }
            if (status == RegistrationStatus::Confirmed) {
                result.refundAmount += registration.paidAmount;
            }
            registration.setStatus(RegistrationStatus::Cancelled);
            registrations_->update(registration);
            ++result.cancelledRegistrations;
        }

        // Крок 2: перехід стану події (може згенерувати виключення → ROLLBACK)
        EventLifecycle lifecycle(event);
        lifecycle.cancel();

        // Крок 3: збереження нового стану події
        events_->update(event);
        result.event = event;
    });
    return result;
}

bool EventService::deleteEvent(int eventId) { return events_->remove(eventId); }

std::vector<EventAction> EventService::allowedActions(int eventId) const {
    Event event = getEvent(eventId);
    return EventLifecycle(event).allowedActions();
}

} // namespace eventmgr
