#include "eventmgr/common/Exceptions.h"

namespace eventmgr {

AppException::AppException(const std::string& message) : std::runtime_error(message) {}

DomainException::DomainException(const std::string& message)
    : AppException("Помилка предметної області: " + message) {}

ValidationException::ValidationException(const std::string& message)
    : DomainException("некоректні дані — " + message) {}

EntityNotFoundException::EntityNotFoundException(const std::string& entityName, int id)
    : DomainException(entityName + " з ID=" + std::to_string(id) + " не знайдено"), id_(id) {}

BusinessRuleException::BusinessRuleException(int ruleNumber, const std::string& message)
    : DomainException("порушено бізнес-правило №" + std::to_string(ruleNumber) + ": " + message),
      ruleNumber_(ruleNumber) {}

RegistrationNotOpenException::RegistrationNotOpenException(const std::string& eventTitle,
                                                           const std::string& stateName)
    : BusinessRuleException(1, "реєстрація на подію «" + eventTitle +
                                   "» неможлива, бо подія перебуває у стані «" + stateName + "»") {}

CapacityExceededException::CapacityExceededException(const std::string& eventTitle, int capacity)
    : BusinessRuleException(2, "подія «" + eventTitle + "» вже має максимальну кількість (" +
                                   std::to_string(capacity) + ") підтверджених учасників") {}

DuplicateRegistrationException::DuplicateRegistrationException(const std::string& contact,
                                                               const std::string& eventTitle)
    : BusinessRuleException(3, "учасник з контактом «" + contact +
                                   "» вже має активну реєстрацію на подію «" + eventTitle + "»") {}

InvalidStateTransitionException::InvalidStateTransitionException(const std::string& fromState,
                                                                 const std::string& action)
    : DomainException("недопустимий перехід: дію «" + action + "» не можна виконати у стані «" +
                      fromState + "»") {}

StorageException::StorageException(const std::string& message)
    : AppException("Помилка бази даних: " + message) {}

TransactionException::TransactionException(const std::string& message)
    : StorageException("транзакцію скасовано (ROLLBACK) — " + message) {}

} // namespace eventmgr
