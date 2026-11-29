// Тести транзакційної операції «скасування події»: COMMIT і ROLLBACK.
#include "TestFixture.h"

#include <algorithm>

namespace eventmgr::test {

namespace {

// Репозиторій-«шпигун»: делегує реальному та рахує виклики update().
// Дозволяє довести, що всередині транзакції зміни справді виконувалися,
// перш ніж були відкочені.
class SpyRegistrationRepository final : public IRegistrationRepository {
public:
    explicit SpyRegistrationRepository(std::shared_ptr<IRegistrationRepository> inner) : inner_(std::move(inner)) {}

    int add(Registration& r) override { return inner_->add(r); }
    std::optional<Registration> getById(int id) const override { return inner_->getById(id); }
    std::vector<Registration> getAll() const override { return inner_->getAll(); }
    std::vector<Registration> findByEvent(int id) const override { return inner_->findByEvent(id); }
    std::vector<Registration> findByStatus(RegistrationStatus s) const override { return inner_->findByStatus(s); }
    std::vector<Registration> findByEventAndStatus(int id, RegistrationStatus s) const override {
        return inner_->findByEventAndStatus(id, s);
    }
    std::optional<Registration> findActiveByEventAndContact(int id, const std::string& c) const override {
        return inner_->findActiveByEventAndContact(id, c);
    }
    int countByEventAndStatus(int id, RegistrationStatus s) const override {
        return inner_->countByEventAndStatus(id, s);
    }
    void update(const Registration& r) override {
        ++updates;
        inner_->update(r);
    }
    bool remove(int id) override { return inner_->remove(id); }

    int updates = 0;

private:
    std::shared_ptr<IRegistrationRepository> inner_;
};

bool allCancelled(const std::vector<Registration>& registrations) {
    return std::ranges::all_of(registrations,
                               [](const Registration& r) { return r.statusValue() == RegistrationStatus::Cancelled; });
}

} // namespace

// Успішне скасування: подія та всі активні реєстрації змінені, COMMIT
TEST_F(EventManagerTest, Transaction_CancelEventCommitsAllChanges) {
    registrationService->registerParticipant(request(openConfId, "p1@test.com"));
    registrationService->registerParticipant(request(openConfId, "p2@test.com"));
    registrationService->registerParticipant(request(openConfId, "p3@test.com", ParticipantCategory::Regular, false));
    transactionLog.clear();

    const auto result = eventService->cancelEvent(openConfId);

    EXPECT_EQ(result.cancelledRegistrations, 3);
    EXPECT_DOUBLE_EQ(result.refundAmount, 2000.0); // повернення лише підтвердженим (2 × 1000)
    EXPECT_EQ(statusInDb(openConfId), EventStatus::Cancelled);
    EXPECT_TRUE(allCancelled(registrationRepo->findByEvent(openConfId)));
    EXPECT_EQ(transactionLog, (std::vector{TransactionEvent::Begin, TransactionEvent::Commit}));
    EXPECT_FALSE(db->inTransaction());
}

// Помилка всередині транзакції: подія триває → недопустимий перехід → ROLLBACK
TEST_F(EventManagerTest, Transaction_CancelEventRollsBackOnError) {
    auto spy = std::make_shared<SpyRegistrationRepository>(registrationRepo);
    EventService service(db, eventRepo, spy);
    const auto before = registrationRepo->findByEvent(inProgressId);
    transactionLog.clear();

    EXPECT_THROW(service.cancelEvent(inProgressId), InvalidStateTransitionException);

    // Дві активні реєстрації були змінені всередині транзакції…
    EXPECT_EQ(spy->updates, 2);
    // …але після ROLLBACK база даних повністю відповідає початковому стану
    const auto after = registrationRepo->findByEvent(inProgressId);
    ASSERT_EQ(after.size(), before.size());
    for (std::size_t i = 0; i < before.size(); ++i) {
        EXPECT_EQ(after[i].status, before[i].status) << "реєстрація ID=" << before[i].id;
    }
    EXPECT_EQ(registrationRepo->countByEventAndStatus(inProgressId, RegistrationStatus::Confirmed), 2);
    EXPECT_EQ(statusInDb(inProgressId), EventStatus::InProgress);
    EXPECT_EQ(transactionLog, (std::vector{TransactionEvent::Begin, TransactionEvent::Rollback}));
    EXPECT_FALSE(db->inTransaction());

    // Після відкату БД працездатна: наступна транзакція успішна
    EXPECT_NO_THROW(eventService->cancelEvent(draftId));
    EXPECT_EQ(statusInDb(draftId), EventStatus::Cancelled);
}

} // namespace eventmgr::test
