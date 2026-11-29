#include "eventmgr/service/RegistrationService.h"

#include "eventmgr/common/DateUtils.h"
#include "eventmgr/common/Exceptions.h"
#include "eventmgr/state/EventLifecycle.h"

#include <algorithm>
#include <cctype>

namespace eventmgr {

namespace {
std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}
} // namespace

RegistrationService::RegistrationService(std::shared_ptr<IEventRepository> events,
                                         std::shared_ptr<IRegistrationRepository> registrations)
    : events_(std::move(events)), registrations_(std::move(registrations)) {}

void RegistrationService::setPricingStrategy(std::unique_ptr<IPricingStrategy> strategy) {
    pricing_.setStrategy(std::move(strategy));
}

const IPricingStrategy& RegistrationService::pricingStrategy() const noexcept { return pricing_.strategy(); }

std::string RegistrationService::normalizeContact(const std::string& contact) {
    std::string result = trim(contact);
    // Нижній регістр лише для ASCII (e-mail, телефон)
    std::ranges::transform(result, result.begin(), [](unsigned char ch) {
        return ch < 128 ? static_cast<char>(std::tolower(ch)) : static_cast<char>(ch);
    });
    return result;
}

Event RegistrationService::loadEvent(int eventId) const {
    if (auto event = events_->getById(eventId)) {
        return *event;
    }
    throw EntityNotFoundException("Подію", eventId);
}

Registration RegistrationService::loadRegistration(int registrationId) const {
    if (auto registration = registrations_->getById(registrationId)) {
        return *registration;
    }
    throw EntityNotFoundException("Реєстрацію", registrationId);
}

int RegistrationService::confirmedCount(int eventId) const {
    return registrations_->countByEventAndStatus(eventId, RegistrationStatus::Confirmed);
}

int RegistrationService::availableSeats(int eventId) const {
    const Event event = loadEvent(eventId);
    return std::max(0, event.maxParticipants - confirmedCount(eventId));
}

// Бізнес-правило 2: місткість події
void RegistrationService::ensureCapacity(const Event& event) const {
    if (confirmedCount(event.id) >= event.maxParticipants) {
        throw CapacityExceededException(event.title, event.maxParticipants);
    }
}

double RegistrationService::quotePrice(const RegistrationRequest& request) const {
    const Event event = loadEvent(request.eventId);
    const auto regDate = request.registrationDate ? date::parse(*request.registrationDate) : date::today();
    return pricing_.calculate(PricingContext{event.price, request.category, regDate, date::parse(event.eventDate)});
}

Registration RegistrationService::registerParticipant(const RegistrationRequest& request) {
    const std::string name = trim(request.participantName);
    const std::string contact = normalizeContact(request.contact);
    if (name.empty()) {
        throw ValidationException("ПІБ учасника не може бути порожнім");
    }
    if (contact.empty()) {
        throw ValidationException("контактні дані учасника не можуть бути порожніми");
    }

    Event event = loadEvent(request.eventId);

    // Бізнес-правило 1: подія має бути у стані відкритої реєстрації (State)
    EventLifecycle lifecycle(event);
    if (!lifecycle.canRegister()) {
        throw RegistrationNotOpenException(event.title, lifecycle.stateName());
    }

    // Бізнес-правило 3: немає іншої активної реєстрації цього учасника
    if (registrations_->findActiveByEventAndContact(event.id, contact)) {
        throw DuplicateRegistrationException(contact, event.title);
    }

    // Бізнес-правило 2: перевірка місткості при одразу підтвердженій реєстрації
    if (request.confirmImmediately) {
        ensureCapacity(event);
    }

    const auto regDate = request.registrationDate ? date::parse(*request.registrationDate) : date::today();

    Registration registration;
    registration.eventId = event.id;
    registration.participantName = name;
    registration.contact = contact;
    registration.registrationDate = date::format(regDate);
    registration.participantCategory = toCode(request.category);
    registration.paidAmount =
        pricing_.calculate(PricingContext{event.price, request.category, regDate, date::parse(event.eventDate)});
    registration.setStatus(request.confirmImmediately ? RegistrationStatus::Confirmed : RegistrationStatus::Pending);
    registrations_->add(registration);
    return registration;
}

Registration RegistrationService::confirmRegistration(int registrationId) {
    Registration registration = loadRegistration(registrationId);
    if (registration.statusValue() != RegistrationStatus::Pending) {
        throw DomainException("підтвердити можна лише реєстрацію зі статусом «" +
                              toDisplay(RegistrationStatus::Pending) + "», поточний — «" +
                              toDisplay(registration.statusValue()) + "»");
    }
    const Event event = loadEvent(registration.eventId);
    const auto status = event.statusValue();
    if (status != EventStatus::RegistrationOpen && status != EventStatus::RegistrationClosed) {
        throw DomainException("підтвердження реєстрацій недоступне у стані події «" + toDisplay(status) + "»");
    }
    ensureCapacity(event); // бізнес-правило 2
    registration.setStatus(RegistrationStatus::Confirmed);
    registrations_->update(registration);
    return registration;
}

Registration RegistrationService::cancelRegistration(int registrationId) {
    Registration registration = loadRegistration(registrationId);
    if (!isActive(registration.statusValue())) {
        throw DomainException("реєстрацію ID=" + std::to_string(registrationId) + " вже скасовано");
    }
    const Event event = loadEvent(registration.eventId);
    const auto status = event.statusValue();
    if (status == EventStatus::InProgress || status == EventStatus::Completed) {
        throw DomainException("не можна скасувати реєстрацію на подію у стані «" + toDisplay(status) + "»");
    }
    registration.setStatus(RegistrationStatus::Cancelled);
    registrations_->update(registration);
    return registration;
}

} // namespace eventmgr
