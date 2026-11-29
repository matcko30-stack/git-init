#pragma once
// Сервіс керування подіями: створення, зміна стану (через State),
// транзакційне скасування події.
// Бізнес-логіка працює з даними тільки через інтерфейси Repository.

#include "eventmgr/db/Database.h"
#include "eventmgr/db/IEventRepository.h"
#include "eventmgr/db/IRegistrationRepository.h"
#include "eventmgr/state/EventLifecycle.h"

#include <memory>
#include <string>
#include <vector>

namespace eventmgr {

// Вхідні дані для створення події
struct EventDraft {
    std::string title;
    std::string category;
    std::string description;
    std::string eventDate; // РРРР-ММ-ДД
    std::string location;
    int maxParticipants = 0;
    double price = 0.0;
};

// Результат транзакційного скасування події
struct CancellationResult {
    Event event;
    int cancelledRegistrations = 0;
    double refundAmount = 0.0; // сума до повернення підтвердженим учасникам
};

class EventService {
public:
    EventService(std::shared_ptr<Database> db, std::shared_ptr<IEventRepository> events,
                 std::shared_ptr<IRegistrationRepository> registrations);

    // Створює подію у стані Draft (з перевіркою даних)
    Event createEvent(const EventDraft& draft);

    // Повертає подію або генерує EntityNotFoundException
    [[nodiscard]] Event getEvent(int eventId) const;
    [[nodiscard]] std::vector<Event> listEvents() const;

    // Перехід стану (State). Для дії Cancel викликається cancelEvent().
    Event changeState(int eventId, EventAction action);
    Event openRegistration(int eventId) { return changeState(eventId, EventAction::OpenRegistration); }
    Event closeRegistration(int eventId) { return changeState(eventId, EventAction::CloseRegistration); }
    Event startEvent(int eventId) { return changeState(eventId, EventAction::Start); }
    Event completeEvent(int eventId) { return changeState(eventId, EventAction::Complete); }

    // ТРАНЗАКЦІЯ: скасування події разом з усіма її активними реєстраціями.
    //   1) кожна активна реєстрація переводиться у статус Cancelled;
    //   2) подія переводиться у стан Cancelled (перевірка State);
    //   3) зміни події зберігаються.
    // Якщо будь-який крок завершується помилкою (наприклад, подія вже триває
    // або завершена — перехід недопустимий), виконується ROLLBACK і жодна
    // реєстрація не залишається скасованою.
    CancellationResult cancelEvent(int eventId);

    // Видалення події (разом із реєстраціями — ON DELETE CASCADE)
    bool deleteEvent(int eventId);

    [[nodiscard]] std::vector<EventAction> allowedActions(int eventId) const;

private:
    std::shared_ptr<Database> db_;
    std::shared_ptr<IEventRepository> events_;
    std::shared_ptr<IRegistrationRepository> registrations_;
};

} // namespace eventmgr
