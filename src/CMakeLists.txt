# ------------------------------------------------------------------------------
# eventdb — статична бібліотека доступу до даних:
#   моделі предметної області, ієрархія виключень, утиліти дат,
#   схема БД (sqlite_orm) та репозиторії (патерн Repository).
# ------------------------------------------------------------------------------
add_library(eventdb STATIC
    common/Exceptions.cpp
    common/DateUtils.cpp
    model/Enums.cpp
    model/Models.cpp
    db/StorageSchema.h
    db/Database.cpp
    db/SqliteEventRepository.cpp
    db/SqliteRegistrationRepository.cpp
)
target_include_directories(eventdb PUBLIC ${PROJECT_SOURCE_DIR}/include)
# sqlite_orm/SQLite — приватні залежності: публічні заголовки їх не містять
target_link_libraries(eventdb PRIVATE sqlite_orm eventmgr_options)

# ------------------------------------------------------------------------------
# eventcore — статична бібліотека бізнес-логіки:
#   бізнес-правила (сервіси), Strategy (ціноутворення), State (життєвий цикл
#   події), аналітичні звіти на std::ranges. Працює з даними лише через
#   інтерфейси Repository з бібліотеки eventdb.
# ------------------------------------------------------------------------------
add_library(eventcore STATIC
    pricing/PricingStrategies.cpp
    state/EventLifecycle.cpp
    service/EventService.cpp
    service/RegistrationService.cpp
    report/ReportService.cpp
)
target_include_directories(eventcore PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(eventcore PUBLIC eventdb PRIVATE eventmgr_options)
