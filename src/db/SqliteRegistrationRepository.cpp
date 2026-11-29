#include "eventmgr/db/SqliteRepositories.h"

#include "StorageSchema.h"

namespace eventmgr {

using namespace sqlite_orm;
using detail::guardStorage;

SqliteRegistrationRepository::SqliteRegistrationRepository(std::shared_ptr<Database> db)
    : db_(std::move(db)) {
    if (!db_) {
        throw StorageException("репозиторій реєстрацій створено без підключення до БД");
    }
}

int SqliteRegistrationRepository::add(Registration& registration) {
    return guardStorage("додавання реєстрації", [&] {
        registration.id = db_->impl().storage.insert(registration);
        return registration.id;
    });
}

std::optional<Registration> SqliteRegistrationRepository::getById(int id) const {
    return guardStorage("отримання реєстрації за ID",
                        [&] { return db_->impl().storage.get_optional<Registration>(id); });
}

std::vector<Registration> SqliteRegistrationRepository::getAll() const {
    return guardStorage("отримання списку реєстрацій",
                        [&] { return db_->impl().storage.get_all<Registration>(order_by(&Registration::id)); });
}

std::vector<Registration> SqliteRegistrationRepository::findByEvent(int eventId) const {
    return guardStorage("пошук реєстрацій події", [&] {
        return db_->impl().storage.get_all<Registration>(where(c(&Registration::eventId) == eventId),
                                                         order_by(&Registration::id));
    });
}

std::vector<Registration> SqliteRegistrationRepository::findByStatus(RegistrationStatus status) const {
    return guardStorage("пошук реєстрацій за статусом", [&] {
        return db_->impl().storage.get_all<Registration>(
            where(c(&Registration::status) == toCode(status)), order_by(&Registration::id));
    });
}

std::vector<Registration> SqliteRegistrationRepository::findByEventAndStatus(int eventId,
                                                                             RegistrationStatus status) const {
    return guardStorage("пошук реєстрацій події за статусом", [&] {
        return db_->impl().storage.get_all<Registration>(
            where(c(&Registration::eventId) == eventId && c(&Registration::status) == toCode(status)),
            order_by(&Registration::id));
    });
}

std::optional<Registration> SqliteRegistrationRepository::findActiveByEventAndContact(
    int eventId, const std::string& contact) const {
    return guardStorage("пошук активної реєстрації учасника", [&]() -> std::optional<Registration> {
        auto found = db_->impl().storage.get_all<Registration>(
            where(c(&Registration::eventId) == eventId && c(&Registration::contact) == contact &&
                  c(&Registration::status) != toCode(RegistrationStatus::Cancelled)),
            limit(1));
        if (found.empty()) {
            return std::nullopt;
        }
        return found.front();
    });
}

int SqliteRegistrationRepository::countByEventAndStatus(int eventId, RegistrationStatus status) const {
    return guardStorage("підрахунок реєстрацій", [&] {
        return db_->impl().storage.count<Registration>(
            where(c(&Registration::eventId) == eventId && c(&Registration::status) == toCode(status)));
    });
}

void SqliteRegistrationRepository::update(const Registration& registration) {
    guardStorage("оновлення реєстрації", [&] { db_->impl().storage.update(registration); });
}

bool SqliteRegistrationRepository::remove(int id) {
    return guardStorage("видалення реєстрації", [&] {
        auto& storage = db_->impl().storage;
        if (storage.count<Registration>(where(c(&Registration::id) == id)) == 0) {
            return false;
        }
        storage.remove<Registration>(id);
        return true;
    });
}

} // namespace eventmgr
