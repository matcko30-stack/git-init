#include "eventmgr/common/Exceptions.h"
#include "eventmgr/model/Event.h"
#include "eventmgr/model/Registration.h"

namespace eventmgr {

EventStatus Event::statusValue() const {
    if (auto value = eventStatusFromCode(status)) {
        return *value;
    }
    throw StorageException("невідомий статус події «" + status + "» (ID=" + std::to_string(id) + ")");
}

void Event::setStatus(EventStatus value) { status = toCode(value); }

RegistrationStatus Registration::statusValue() const {
    if (auto value = registrationStatusFromCode(status)) {
        return *value;
    }
    throw StorageException("невідомий статус реєстрації «" + status + "» (ID=" + std::to_string(id) +
                           ")");
}

void Registration::setStatus(RegistrationStatus value) { status = toCode(value); }

ParticipantCategory Registration::categoryValue() const {
    if (auto value = participantCategoryFromCode(participantCategory)) {
        return *value;
    }
    throw StorageException("невідома категорія учасника «" + participantCategory + "»");
}

} // namespace eventmgr
