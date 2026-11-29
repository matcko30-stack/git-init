#pragma once
// Заповнення БД демонстраційними даними (через сервіси, без прямого SQL).

#include "eventmgr/service/EventService.h"
#include "eventmgr/service/RegistrationService.h"

namespace app {

struct SeedSummary {
    int events = 0;
    int registrations = 0;
};

// Дати подій обчислюються відносно сьогоднішнього дня, щоб стани
// (заплановані / завершені) виглядали правдоподібно.
SeedSummary seedSampleData(eventmgr::EventService& events, eventmgr::RegistrationService& registrations);

} // namespace app
