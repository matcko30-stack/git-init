#pragma once
// Публічний інтерфейс підключення до файлової БД SQLite.
//
// Конкретний тип сховища sqlite_orm — дуже великий шаблонний тип, тому він
// прихований за ідіомою PIMPL (Database::Impl визначено лише всередині
// бібліотеки). Завдяки цьому консольний застосунок не бачить ні SQL, ні ORM.

#include <functional>
#include <memory>
#include <string>

namespace eventmgr {

// Події транзакції — для журналювання/демонстрації в консолі
enum class TransactionEvent { Begin, Commit, Rollback };

class Database {
public:
    // path — шлях до файлу БД (або ":memory:" для тимчасової БД у пам'яті)
    explicit Database(std::string path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // Створення / синхронізація структури таблиць
    void initSchema();

    // Видалення всіх даних (структура таблиць зберігається)
    void clearAll();

    [[nodiscard]] const std::string& path() const noexcept;

    // Виконати декілька взаємопов'язаних змін в одній транзакції.
    // Успіх → COMMIT; будь-яке виключення → ROLLBACK і повторна генерація
    // того самого виключення. БД не залишається у частково зміненому стані.
    void runInTransaction(const std::function<void()>& work);

    [[nodiscard]] bool inTransaction() const noexcept;

    // Необов'язковий слухач подій транзакції (BEGIN / COMMIT / ROLLBACK)
    void setTransactionListener(std::function<void(TransactionEvent)> listener);

    // Внутрішня реалізація (визначена в src/db/StorageSchema.h)
    struct Impl;
    [[nodiscard]] Impl& impl() noexcept { return *impl_; }

private:
    std::unique_ptr<Impl> impl_;
};

} // namespace eventmgr
