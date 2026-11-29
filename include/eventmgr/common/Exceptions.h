#pragma once
// Ієрархія виключень застосунку.
//
//   AppException                     — базовий клас усіх помилок програми
//   ├── DomainException              — помилки бізнес-логіки та предметної області
//   │   ├── ValidationException      — некоректні вхідні дані сутності
//   │   ├── EntityNotFoundException  — сутність з указаним ID не знайдено
//   │   ├── BusinessRuleException    — порушення бізнес-правила (з номером правила)
//   │   │   ├── RegistrationNotOpenException   — правило 1
//   │   │   ├── CapacityExceededException      — правило 2
//   │   │   └── DuplicateRegistrationException — правило 3
//   │   └── InvalidStateTransitionException     — недопустимий перехід State
//   └── StorageException             — помилки зберігання даних / роботи з БД
//       └── TransactionException     — помилка транзакції (виконано ROLLBACK)

#include <stdexcept>
#include <string>

namespace eventmgr {

class AppException : public std::runtime_error {
public:
    explicit AppException(const std::string& message);
};

// ------------------------------------------------------------ предметна область
class DomainException : public AppException {
public:
    explicit DomainException(const std::string& message);
};

class ValidationException : public DomainException {
public:
    explicit ValidationException(const std::string& message);
};

class EntityNotFoundException : public DomainException {
public:
    EntityNotFoundException(const std::string& entityName, int id);
    [[nodiscard]] int id() const noexcept { return id_; }

private:
    int id_;
};

class BusinessRuleException : public DomainException {
public:
    BusinessRuleException(int ruleNumber, const std::string& message);
    [[nodiscard]] int ruleNumber() const noexcept { return ruleNumber_; }

private:
    int ruleNumber_;
};

class RegistrationNotOpenException : public BusinessRuleException {
public:
    RegistrationNotOpenException(const std::string& eventTitle, const std::string& stateName);
};

class CapacityExceededException : public BusinessRuleException {
public:
    CapacityExceededException(const std::string& eventTitle, int capacity);
};

class DuplicateRegistrationException : public BusinessRuleException {
public:
    DuplicateRegistrationException(const std::string& contact, const std::string& eventTitle);
};

class InvalidStateTransitionException : public DomainException {
public:
    InvalidStateTransitionException(const std::string& fromState, const std::string& action);
};

// ------------------------------------------------------------ зберігання даних
class StorageException : public AppException {
public:
    explicit StorageException(const std::string& message);
};

class TransactionException : public StorageException {
public:
    explicit TransactionException(const std::string& message);
};

} // namespace eventmgr
