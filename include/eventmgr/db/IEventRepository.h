#pragma once
// Патерн Repository: абстрактний інтерфейс доступу до подій.
// Бізнес-логіка залежить лише від цього інтерфейсу, а не від SQLite/ORM.

#include "eventmgr/model/Enums.h"
#include "eventmgr/model/Event.h"

#include <optional>
#include <string>
#include <vector>

namespace eventmgr {

class IEventRepository {
public:
    virtual ~IEventRepository() = default;

    // 1. Додавання нового запису (повертає згенерований ID і записує його в event.id)
    virtual int add(Event& event) = 0;

    // 2. Отримання запису за ідентифікатором (std::nullopt — запису немає)
    [[nodiscard]] virtual std::optional<Event> getById(int id) const = 0;

    // 3. Отримання колекції записів (впорядковано за датою проведення)
    [[nodiscard]] virtual std::vector<Event> getAll() const = 0;

    // 4. Вибірки за критеріями предметної області
    [[nodiscard]] virtual std::vector<Event> findByCategory(const std::string& category) const = 0;
    [[nodiscard]] virtual std::vector<Event> findByStatus(EventStatus status) const = 0;
    [[nodiscard]] virtual std::vector<Event> findByDateRange(const std::string& fromDate,
                                                             const std::string& toDate) const = 0;
    [[nodiscard]] virtual std::vector<Event> findByPriceRange(double minPrice, double maxPrice) const = 0;

    // Оновлення існуючого запису
    virtual void update(const Event& event) = 0;

    // 5. Видалення запису (true — запис існував і був видалений).
    // Реєстрації події видаляються каскадно (ON DELETE CASCADE).
    virtual bool remove(int id) = 0;
};

} // namespace eventmgr
