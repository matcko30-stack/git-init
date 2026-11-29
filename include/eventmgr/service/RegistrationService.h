#pragma once
// Сервіс реєстрації учасників. Реалізує три бізнес-правила варіанта:
//   1. Реєстрація можлива лише для події у стані RegistrationOpen.
//   2. Кількість підтверджених реєстрацій не може перевищувати місткість події.
//   3. Один учасник (за контактом) не може мати декілька активних реєстрацій
//      на одну й ту саму подію.
// Вартість участі розраховується поточною стратегією (патерн Strategy).

#include "eventmgr/db/IEventRepository.h"
#include "eventmgr/db/IRegistrationRepository.h"
#include "eventmgr/pricing/PricingStrategies.h"

#include <memory>
#include <optional>
#include <string>

namespace eventmgr {

struct RegistrationRequest {
    int eventId = 0;
    std::string participantName;
    std::string contact;
    ParticipantCategory category = ParticipantCategory::Regular;
    std::optional<std::string> registrationDate; // якщо не задано — сьогодні
    bool confirmImmediately = true;              // false → статус Pending
};

class RegistrationService {
public:
    RegistrationService(std::shared_ptr<IEventRepository> events,
                        std::shared_ptr<IRegistrationRepository> registrations);

    // Заміна стратегії ціноутворення під час виконання
    void setPricingStrategy(std::unique_ptr<IPricingStrategy> strategy);
    [[nodiscard]] const IPricingStrategy& pricingStrategy() const noexcept;

    // Попередній розрахунок вартості без створення реєстрації
    [[nodiscard]] double quotePrice(const RegistrationRequest& request) const;

    // Реєстрація учасника (правила 1, 3, а при підтвердженні — і 2)
    Registration registerParticipant(const RegistrationRequest& request);

    // Підтвердження реєстрації зі статусом Pending (правило 2)
    Registration confirmRegistration(int registrationId);

    // Скасування реєстрації (звільняє місце)
    Registration cancelRegistration(int registrationId);

    [[nodiscard]] int confirmedCount(int eventId) const;
    [[nodiscard]] int availableSeats(int eventId) const;

    // Нормалізація контакту для порівняння: обрізання пробілів, нижній регістр
    [[nodiscard]] static std::string normalizeContact(const std::string& contact);

private:
    [[nodiscard]] Event loadEvent(int eventId) const;
    [[nodiscard]] Registration loadRegistration(int registrationId) const;
    void ensureCapacity(const Event& event) const;

    std::shared_ptr<IEventRepository> events_;
    std::shared_ptr<IRegistrationRepository> registrations_;
    PricingCalculator pricing_;
};

} // namespace eventmgr
