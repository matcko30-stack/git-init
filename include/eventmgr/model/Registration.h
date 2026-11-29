#pragma once
// Сутність «Реєстрація» (таблиця registrations).
// Кожна реєстрація належить одній події (зовнішній ключ event_id).

#include "eventmgr/model/Enums.h"

#include <string>

namespace eventmgr {

struct Registration {
    int id = 0;                          // первинний ключ (AUTOINCREMENT)
    int eventId = 0;                     // ID події (FOREIGN KEY → events.id)
    std::string participantName;         // ПІБ учасника
    std::string contact;                 // контактні дані (e-mail / телефон)
    std::string registrationDate;        // дата реєстрації, РРРР-ММ-ДД
    std::string status = "Pending";      // код RegistrationStatus
    std::string participantCategory = "Regular"; // код ParticipantCategory
    double paidAmount = 0.0;             // розрахована вартість участі, грн

    [[nodiscard]] RegistrationStatus statusValue() const;
    void setStatus(RegistrationStatus value);
    [[nodiscard]] ParticipantCategory categoryValue() const;
};

} // namespace eventmgr
