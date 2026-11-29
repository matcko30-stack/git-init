#include "eventmgr/db/SqliteRepositories.h"

#include "StorageSchema.h"

namespace eventmgr {

using namespace sqlite_orm;
using detail::guardStorage;

SqliteEventRepository::SqliteEventRepository(std::shared_ptr<Database> db) : db_(std::move(db)) {
    if (!db_) {
        throw StorageException("репозиторій подій створено без підключення до БД");
    }
}

int SqliteEventRepository::add(Event& event) {
    return guardStorage("додавання події", [&] {
        event.id = db_->impl().storage.insert(event);
        return event.id;
    });
}

std::optional<Event> SqliteEventRepository::getById(int id) const {
    return guardStorage("отримання події за ID", [&] { return db_->impl().storage.get_optional<Event>(id); });
}

std::vector<Event> SqliteEventRepository::getAll() const {
    return guardStorage("отримання списку подій", [&] {
        return db_->impl().storage.get_all<Event>(multi_order_by(order_by(&Event::eventDate), order_by(&Event::id)));
    });
}

std::vector<Event> SqliteEventRepository::findByCategory(const std::string& category) const {
    return guardStorage("пошук подій за категорією", [&] {
        return db_->impl().storage.get_all<Event>(where(c(&Event::category) == category),
                                                  order_by(&Event::eventDate));
    });
}

std::vector<Event> SqliteEventRepository::findByStatus(EventStatus status) const {
    return guardStorage("пошук подій за станом", [&] {
        return db_->impl().storage.get_all<Event>(where(c(&Event::status) == toCode(status)),
                                                  order_by(&Event::eventDate));
    });
}

std::vector<Event> SqliteEventRepository::findByDateRange(const std::string& fromDate,
                                                          const std::string& toDate) const {
    // Дати у форматі РРРР-ММ-ДД коректно порівнюються як рядки
    return guardStorage("пошук подій за діапазоном дат", [&] {
        return db_->impl().storage.get_all<Event>(where(between(&Event::eventDate, fromDate, toDate)),
                                                  order_by(&Event::eventDate));
    });
}

std::vector<Event> SqliteEventRepository::findByPriceRange(double minPrice, double maxPrice) const {
    return guardStorage("пошук подій за діапазоном вартості", [&] {
        return db_->impl().storage.get_all<Event>(
            where(c(&Event::price) >= minPrice && c(&Event::price) <= maxPrice), order_by(&Event::price));
    });
}

void SqliteEventRepository::update(const Event& event) {
    guardStorage("оновлення події", [&] { db_->impl().storage.update(event); });
}

bool SqliteEventRepository::remove(int id) {
    return guardStorage("видалення події", [&] {
        auto& storage = db_->impl().storage;
        if (storage.count<Event>(where(c(&Event::id) == id)) == 0) {
            return false;
        }
        storage.remove<Event>(id);
        return true;
    });
}

} // namespace eventmgr
