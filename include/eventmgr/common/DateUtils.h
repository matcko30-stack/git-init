#pragma once
// Допоміжні функції роботи з датами у форматі ISO 8601 (РРРР-ММ-ДД).
// Дати зберігаються в БД як TEXT, а в бізнес-логіці — як std::chrono::sys_days.

#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace eventmgr::date {

// Розбір рядка «РРРР-ММ-ДД». Повертає std::nullopt для некоректної дати.
[[nodiscard]] std::optional<std::chrono::sys_days> tryParse(std::string_view text);

// Розбір з генерацією ValidationException у разі помилки.
[[nodiscard]] std::chrono::sys_days parse(std::string_view text);

// Перетворення дати в рядок «РРРР-ММ-ДД».
[[nodiscard]] std::string format(std::chrono::sys_days day);

// Поточна дата (UTC).
[[nodiscard]] std::chrono::sys_days today();

// Кількість днів від `from` до `to` (може бути від'ємною).
[[nodiscard]] int daysBetween(std::chrono::sys_days from, std::chrono::sys_days to);

// Ключ місяця «РРРР-ММ» для групування.
[[nodiscard]] std::string monthKey(std::string_view isoDate);

} // namespace eventmgr::date
