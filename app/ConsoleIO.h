#pragma once
// Допоміжні функції консольного введення/виведення (UTF-8, українська мова).

#include <cstddef>
#include <optional>
#include <string>

namespace console {

// Налаштування консолі Windows на UTF-8
void setup();

// Читання рядка. std::nullopt — кінець вводу (EOF)
std::optional<std::string> readLine(const std::string& prompt);

// Рядок з повторним запитом, доки не буде введено непорожнє значення
std::string readRequired(const std::string& prompt);

// Ціле число в діапазоні [min, max] з повторним запитом
int readInt(const std::string& prompt, int min, int max);

// Дійсне число ≥ min
double readDouble(const std::string& prompt, double min);

// Кількість символів (кодових точок) UTF-8-рядка
std::size_t displayWidth(const std::string& text);

// Доповнення пробілами до ширини width (з урахуванням UTF-8)
std::string pad(const std::string& text, std::size_t width);

// Обрізання рядка до width символів (з «…»)
std::string clip(const std::string& text, std::size_t width);

std::string money(double value);   // «1 234.50 грн»
std::string percent(double ratio); // 0.756 → «75.6%»
std::string fixed(double value, int digits = 2);

void title(const std::string& text);   // заголовок розділу
void success(const std::string& text); // [OK] ...
void error(const std::string& text);   // [ПОМИЛКА] ...
void info(const std::string& text);    // ...

} // namespace console
