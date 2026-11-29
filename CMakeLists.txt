# Кореневий файл збирання проєкту «Управління подіями та реєстрацією учасників»
cmake_minimum_required(VERSION 3.20)

project(EventManager
    VERSION 1.0.0
    DESCRIPTION "Консольна система керування подіями та реєстрацією учасників"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(EVENTMGR_BUILD_TESTS "Збирати модульні тести (GoogleTest)" ON)
option(EVENTMGR_BUILD_APP   "Збирати консольний застосунок" ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Тип збирання" FORCE)
endif()

# Загальні прапорці компілятора для власних цілей проєкту
add_library(eventmgr_options INTERFACE)
if(MSVC)
    # /utf-8 — вихідні файли та рядки у UTF-8 (український текст)
    # /bigobj — sqlite_orm генерує дуже багато шаблонного коду
    target_compile_options(eventmgr_options INTERFACE /utf-8 /W4 /permissive- /EHsc /bigobj /Zc:__cplusplus)
    target_compile_definitions(eventmgr_options INTERFACE _CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
    target_compile_options(eventmgr_options INTERFACE -Wall -Wextra -Wpedantic)
endif()

# Сторонні залежності: SQLite, sqlite_orm, GoogleTest
include(cmake/Dependencies.cmake)

# Бібліотеки проєкту (статичні)
add_subdirectory(src)

if(EVENTMGR_BUILD_APP)
    add_subdirectory(app)
endif()

if(EVENTMGR_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
