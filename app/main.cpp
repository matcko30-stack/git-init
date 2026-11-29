// Точка входу консольного застосунку «Управління подіями та реєстрацією учасників».

#include "eventmgr/common/DateUtils.h"
#include "eventmgr/model/Enums.h"

#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // Український текст у консолі Windows виводиться в UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::cout << "Система управління подіями та реєстрацією учасників\n";
    std::cout << "Сьогодні: " << eventmgr::date::format(eventmgr::date::today()) << '\n';
    std::cout << "Початковий стан нової події: " << eventmgr::toDisplay(eventmgr::EventStatus::Draft)
              << '\n';
    return 0;
}
