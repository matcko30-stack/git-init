#pragma once
// Сутність «Подія» (таблиця events).
// Проста структура без логіки — саме її відображає ORM на таблицю БД.

#include "eventmgr/model/Enums.h"

#include <string>

namespace eventmgr {

struct Event {
    int id = 0;                  // первинний ключ (AUTOINCREMENT)
    std::string title;           // назва
    std::string category;        // категорія події (Конференція, Воркшоп, ...)
    std::string description;     // опис
    std::string eventDate;       // дата проведення, РРРР-ММ-ДД
    std::string location;        // місце проведення
    int maxParticipants = 0;     // місткість (максимум підтверджених учасників)
    double price = 0.0;          // базова вартість участі, грн
    std::string status = "Draft"; // код EventStatus

    [[nodiscard]] EventStatus statusValue() const;
    void setStatus(EventStatus value);
};

} // namespace eventmgr
