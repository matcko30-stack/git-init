// Точка входу консольного застосунку «Управління подіями та реєстрацією учасників».
//
// Параметри командного рядка:
//   --db <шлях>  файл бази даних (за замовчуванням events.db)
//   --demo       виконати демонстраційний сценарій і завершити роботу
//   --seed       перезаповнити БД демонстраційними даними без запиту
//   --help       довідка

#include "ConsoleApp.h"
#include "ConsoleIO.h"

#include "eventmgr/common/Exceptions.h"

#include <exception>
#include <iostream>
#include <string>

namespace {
void printHelp() {
    std::cout << "Використання: event_manager [--db <файл>] [--demo] [--seed]\n"
              << "  --db <файл>  файл бази даних SQLite (за замовчуванням events.db)\n"
              << "  --demo       покрокова демонстрація всіх функцій (БД у пам'яті)\n"
              << "  --seed       заповнити БД демонстраційними даними\n";
}
} // namespace

int main(int argc, char* argv[]) {
    console::setup();

    std::string dbPath = "events.db";
    bool demo = false;
    bool seed = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--db" && i + 1 < argc) {
            dbPath = argv[++i];
        } else if (arg == "--demo") {
            demo = true;
        } else if (arg == "--seed") {
            seed = true;
        } else if (arg == "--help" || arg == "-h") {
            printHelp();
            return 0;
        } else {
            std::cerr << "Невідомий параметр: " << arg << '\n';
            printHelp();
            return 2;
        }
    }

    try {
        if (demo) {
            return app::ConsoleApp::runDemo();
        }
        app::ConsoleApp application(dbPath);
        if (seed) {
            application.seed(false);
        }
        return application.run();
    } catch (const eventmgr::StorageException& e) {
        std::cerr << "Критична помилка зберігання даних: " << e.what() << '\n';
        return 1;
    } catch (const eventmgr::AppException& e) {
        std::cerr << "Помилка програми: " << e.what() << '\n';
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Непередбачена помилка: " << e.what() << '\n';
        return 1;
    }
}
