#include "ConsoleIO.h"

#include <charconv>
#include <cstdio>
#include <iostream>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

namespace console {

void setup() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(true);
}

namespace {

#ifdef _WIN32
// У консолі Windows кирилицю надійно можна прочитати лише як UTF-16
// (ReadConsoleW) з подальшим перетворенням у UTF-8.
std::optional<std::string> readConsoleUtf8() {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (input == INVALID_HANDLE_VALUE || !GetConsoleMode(input, &mode)) {
        return std::nullopt; // не консоль (перенаправлений ввід)
    }
    std::wstring wide;
    wchar_t buffer[512];
    for (;;) {
        DWORD read = 0;
        if (!ReadConsoleW(input, buffer, static_cast<DWORD>(std::size(buffer)), &read, nullptr) || read == 0) {
            if (wide.empty()) {
                return std::string("\x04"); // EOF-маркер
            }
            break;
        }
        wide.append(buffer, read);
        if (wide.find(L'\n') != std::wstring::npos) {
            break;
        }
    }
    while (!wide.empty() && (wide.back() == L'\n' || wide.back() == L'\r')) {
        wide.pop_back();
    }
    if (wide.empty()) {
        return std::string{};
    }
    const int size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0,
                                         nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), result.data(), size, nullptr,
                        nullptr);
    return result;
}
#endif

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

} // namespace

std::optional<std::string> readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
#ifdef _WIN32
    if (auto line = readConsoleUtf8()) {
        if (*line == "\x04") {
            return std::nullopt;
        }
        return trim(*line);
    }
#endif
    std::string line;
    if (!std::getline(std::cin, line)) {
        return std::nullopt;
    }
    return trim(line);
}

std::string readRequired(const std::string& prompt) {
    for (;;) {
        auto line = readLine(prompt);
        if (!line) {
            throw std::runtime_error("ввід завершено");
        }
        if (!line->empty()) {
            return *line;
        }
        error("значення не може бути порожнім, спробуйте ще раз");
    }
}

int readInt(const std::string& prompt, int min, int max) {
    for (;;) {
        const std::string line = readRequired(prompt);
        int value = 0;
        auto [ptr, ec] = std::from_chars(line.data(), line.data() + line.size(), value);
        if (ec == std::errc{} && ptr == line.data() + line.size() && value >= min && value <= max) {
            return value;
        }
        error("введіть ціле число від " + std::to_string(min) + " до " + std::to_string(max));
    }
}

double readDouble(const std::string& prompt, double min) {
    for (;;) {
        std::string line = readRequired(prompt);
        for (auto& ch : line) {
            if (ch == ',') {
                ch = '.'; // дозволяємо десяткову кому
            }
        }
        double value = 0.0;
        auto [ptr, ec] = std::from_chars(line.data(), line.data() + line.size(), value);
        if (ec == std::errc{} && ptr == line.data() + line.size() && value >= min) {
            return value;
        }
        error("введіть число не менше " + fixed(min));
    }
}

std::size_t displayWidth(const std::string& text) {
    std::size_t count = 0;
    for (unsigned char ch : text) {
        if ((ch & 0xC0) != 0x80) { // не байт-продовження UTF-8
            ++count;
        }
    }
    return count;
}

std::string pad(const std::string& text, std::size_t width) {
    const auto current = displayWidth(text);
    return current >= width ? text : text + std::string(width - current, ' ');
}

std::string clip(const std::string& text, std::size_t width) {
    if (displayWidth(text) <= width) {
        return text;
    }
    std::string result;
    std::size_t count = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto ch = static_cast<unsigned char>(text[i]);
        if ((ch & 0xC0) != 0x80) {
            if (count == width - 1) {
                break;
            }
            ++count;
        }
        result += text[i];
    }
    return result + "…";
}

std::string fixed(double value, int digits) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.*f", digits, value);
    return buffer;
}

std::string money(double value) { return fixed(value, 2) + " грн"; }

std::string percent(double ratio) { return fixed(ratio * 100.0, 1) + "%"; }

void title(const std::string& text) {
    std::cout << "\n══════ " << text << " ══════\n";
}
void success(const std::string& text) { std::cout << "  [OK] " << text << '\n'; }
void error(const std::string& text) { std::cout << "  [ПОМИЛКА] " << text << '\n'; }
void info(const std::string& text) { std::cout << "  " << text << '\n'; }

} // namespace console
