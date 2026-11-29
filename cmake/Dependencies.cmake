# Завантаження та підключення сторонніх бібліотек через FetchContent.
# Окремий сервер СУБД не потрібен: SQLite збирається зі сирців (amalgamation).
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# ---------------------------------------------------------------- SQLite 3
# Архів amalgamation не містить CMakeLists.txt, тому SOURCE_SUBDIR вказує
# на неіснуючий каталог: FetchContent лише завантажує файли.
FetchContent_Declare(sqlite3_src
    URL      https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip
    URL_HASH SHA256=77823cb110929c2bcb0f5d48e4833b5c59a8a6e40cdea3936b99e199dbbe5784
    SOURCE_SUBDIR _no_cmake_
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(sqlite3_src)

add_library(sqlite3 STATIC ${sqlite3_src_SOURCE_DIR}/sqlite3.c)
target_include_directories(sqlite3 SYSTEM PUBLIC ${sqlite3_src_SOURCE_DIR})
target_compile_definitions(sqlite3 PUBLIC SQLITE_THREADSAFE=1 PRIVATE SQLITE_DEFAULT_FOREIGN_KEYS=1)
set_target_properties(sqlite3 PROPERTIES POSITION_INDEPENDENT_CODE ON)
# На Linux/macOS SQLite потребує бібліотек потоків і динамічного завантаження
find_package(Threads REQUIRED)
target_link_libraries(sqlite3 PUBLIC Threads::Threads ${CMAKE_DL_LIBS})

# ---------------------------------------------------------------- sqlite_orm
# Header-only ORM для C++. Власний CMake бібліотеки не використовуємо,
# щоб не залежати від системного пакета SQLite3.
FetchContent_Declare(sqlite_orm_src
    URL https://github.com/fnc12/sqlite_orm/archive/refs/tags/v1.9.1.tar.gz
    SOURCE_SUBDIR _no_cmake_
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(sqlite_orm_src)

add_library(sqlite_orm INTERFACE)
target_include_directories(sqlite_orm SYSTEM INTERFACE ${sqlite_orm_src_SOURCE_DIR}/include)
target_link_libraries(sqlite_orm INTERFACE sqlite3)

# ---------------------------------------------------------------- GoogleTest
if(EVENTMGR_BUILD_TESTS)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    # На Windows використовуємо спільний CRT, як і решта проєкту
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()
