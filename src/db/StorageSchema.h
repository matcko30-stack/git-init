#pragma once
// ВНУТРІШНІЙ заголовок бібліотеки eventdb (не входить до публічного API).
// Опис відображення класів предметної області на таблиці SQLite через sqlite_orm.

#include "eventmgr/common/Exceptions.h"
#include "eventmgr/db/Database.h"
#include "eventmgr/model/Event.h"
#include "eventmgr/model/Registration.h"

#include <sqlite_orm/sqlite_orm.h>

#include <string>
#include <system_error>
#include <utility>

namespace eventmgr::detail {

// Схема БД:
//   events(id PK, title, category, description, event_date, location,
//          max_participants CHECK > 0, price CHECK >= 0, status)
//   registrations(id PK, event_id FK → events.id ON DELETE CASCADE,
//          participant_name, contact, registration_date, status,
//          participant_category, paid_amount)
inline auto makeStorage(const std::string& path) {
    using namespace sqlite_orm;
    return make_storage(
        path,
        make_table("events",
                   make_column("id", &Event::id, primary_key().autoincrement()),
                   make_column("title", &Event::title),
                   make_column("category", &Event::category),
                   make_column("description", &Event::description),
                   make_column("event_date", &Event::eventDate),
                   make_column("location", &Event::location),
                   make_column("max_participants", &Event::maxParticipants),
                   make_column("price", &Event::price),
                   make_column("status", &Event::status),
                   check(c(&Event::maxParticipants) > 0),
                   check(c(&Event::price) >= 0.0)),
        make_table("registrations",
                   make_column("id", &Registration::id, primary_key().autoincrement()),
                   make_column("event_id", &Registration::eventId),
                   make_column("participant_name", &Registration::participantName),
                   make_column("contact", &Registration::contact),
                   make_column("registration_date", &Registration::registrationDate),
                   make_column("status", &Registration::status),
                   make_column("participant_category", &Registration::participantCategory),
                   make_column("paid_amount", &Registration::paidAmount),
                   foreign_key(&Registration::eventId).references(&Event::id).on_delete.cascade()));
}

using Storage = decltype(makeStorage(std::string{}));

// Перетворює низькорівневі помилки SQLite/ORM на StorageException
template <typename Func>
decltype(auto) guardStorage(const char* operation, Func&& func) {
    try {
        return std::forward<Func>(func)();
    } catch (const std::system_error& error) {
        throw StorageException(std::string(operation) + " — " + error.what());
    }
}

} // namespace eventmgr::detail

namespace eventmgr {

struct Database::Impl {
    explicit Impl(std::string dbPath);

    std::string path;
    detail::Storage storage;
    bool inTransaction = false;
    std::function<void(TransactionEvent)> listener;

    void notify(TransactionEvent event) const {
        if (listener) {
            listener(event);
        }
    }
};

} // namespace eventmgr
