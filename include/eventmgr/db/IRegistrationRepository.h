#pragma once
// Патерн Repository: абстрактний інтерфейс доступу до реєстрацій учасників.

#include "eventmgr/model/Enums.h"
#include "eventmgr/model/Registration.h"

#include <optional>
#include <string>
#include <vector>

namespace eventmgr {

class IRegistrationRepository {
public:
    virtual ~IRegistrationRepository() = default;

    // 1. Додавання
    virtual int add(Registration& registration) = 0;

    // 2. Отримання за ID
    [[nodiscard]] virtual std::optional<Registration> getById(int id) const = 0;

    // 3. Уся колекція
    [[nodiscard]] virtual std::vector<Registration> getAll() const = 0;

    // 4. Вибірки за критеріями
    [[nodiscard]] virtual std::vector<Registration> findByEvent(int eventId) const = 0;
    [[nodiscard]] virtual std::vector<Registration> findByStatus(RegistrationStatus status) const = 0;
    [[nodiscard]] virtual std::vector<Registration> findByEventAndStatus(int eventId,
                                                                         RegistrationStatus status) const = 0;
    // Активна (не скасована) реєстрація учасника з даним контактом на подію
    [[nodiscard]] virtual std::optional<Registration> findActiveByEventAndContact(
        int eventId, const std::string& contact) const = 0;
    [[nodiscard]] virtual int countByEventAndStatus(int eventId, RegistrationStatus status) const = 0;

    // Оновлення
    virtual void update(const Registration& registration) = 0;

    // 5. Видалення
    virtual bool remove(int id) = 0;
};

} // namespace eventmgr
