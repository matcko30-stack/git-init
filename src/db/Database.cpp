#include "eventmgr/db/Database.h"

#include "StorageSchema.h"

#include <sqlite3.h>

namespace eventmgr {

Database::Impl::Impl(std::string dbPath)
    : path(std::move(dbPath)), storage(detail::makeStorage(path)) {
    // Увімкнення перевірки зовнішніх ключів для кожного з'єднання
    storage.on_open = [](sqlite3* db) { sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr); };
    // Одне постійне з'єднання: потрібне для БД у пам'яті та транзакцій
    storage.open_forever();
}

Database::Database(std::string path) {
    impl_ = detail::guardStorage("відкриття БД", [&] { return std::make_unique<Impl>(std::move(path)); });
}

Database::~Database() = default;

void Database::initSchema() {
    detail::guardStorage("створення структури БД", [&] { impl_->storage.sync_schema(); });
}

void Database::clearAll() {
    detail::guardStorage("очищення БД", [&] {
        impl_->storage.remove_all<Registration>();
        impl_->storage.remove_all<Event>();
    });
}

const std::string& Database::path() const noexcept { return impl_->path; }

bool Database::inTransaction() const noexcept { return impl_->inTransaction; }

void Database::setTransactionListener(std::function<void(TransactionEvent)> listener) {
    impl_->listener = std::move(listener);
}

void Database::runInTransaction(const std::function<void()>& work) {
    if (impl_->inTransaction) {
        throw TransactionException("вкладені транзакції не підтримуються");
    }
    auto& storage = impl_->storage;
    detail::guardStorage("BEGIN TRANSACTION", [&] { storage.begin_transaction(); });
    impl_->inTransaction = true;
    impl_->notify(TransactionEvent::Begin);
    try {
        work();
        storage.commit();
        impl_->inTransaction = false;
        impl_->notify(TransactionEvent::Commit);
    } catch (...) {
        // Відкат усіх змін, зроблених у межах транзакції
        try {
            storage.rollback();
        } catch (const std::system_error& error) {
            impl_->inTransaction = false;
            throw TransactionException(std::string("не вдалося виконати ROLLBACK: ") + error.what());
        }
        impl_->inTransaction = false;
        impl_->notify(TransactionEvent::Rollback);
        throw; // повторно генеруємо початкове виключення
    }
}

} // namespace eventmgr
