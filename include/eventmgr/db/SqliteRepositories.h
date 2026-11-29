#pragma once
// Реалізації репозиторіїв поверх SQLite (через sqlite_orm).
// Помилки ORM/SQLite перетворюються на StorageException.

#include "eventmgr/db/Database.h"
#include "eventmgr/db/IEventRepository.h"
#include "eventmgr/db/IRegistrationRepository.h"

#include <memory>

namespace eventmgr {

class SqliteEventRepository final : public IEventRepository {
public:
    explicit SqliteEventRepository(std::shared_ptr<Database> db);

    int add(Event& event) override;
    [[nodiscard]] std::optional<Event> getById(int id) const override;
    [[nodiscard]] std::vector<Event> getAll() const override;
    [[nodiscard]] std::vector<Event> findByCategory(const std::string& category) const override;
    [[nodiscard]] std::vector<Event> findByStatus(EventStatus status) const override;
    [[nodiscard]] std::vector<Event> findByDateRange(const std::string& fromDate,
                                                     const std::string& toDate) const override;
    [[nodiscard]] std::vector<Event> findByPriceRange(double minPrice, double maxPrice) const override;
    void update(const Event& event) override;
    bool remove(int id) override;

private:
    std::shared_ptr<Database> db_;
};

class SqliteRegistrationRepository final : public IRegistrationRepository {
public:
    explicit SqliteRegistrationRepository(std::shared_ptr<Database> db);

    int add(Registration& registration) override;
    [[nodiscard]] std::optional<Registration> getById(int id) const override;
    [[nodiscard]] std::vector<Registration> getAll() const override;
    [[nodiscard]] std::vector<Registration> findByEvent(int eventId) const override;
    [[nodiscard]] std::vector<Registration> findByStatus(RegistrationStatus status) const override;
    [[nodiscard]] std::vector<Registration> findByEventAndStatus(int eventId,
                                                                 RegistrationStatus status) const override;
    [[nodiscard]] std::optional<Registration> findActiveByEventAndContact(
        int eventId, const std::string& contact) const override;
    [[nodiscard]] int countByEventAndStatus(int eventId, RegistrationStatus status) const override;
    void update(const Registration& registration) override;
    bool remove(int id) override;

private:
    std::shared_ptr<Database> db_;
};

} // namespace eventmgr
