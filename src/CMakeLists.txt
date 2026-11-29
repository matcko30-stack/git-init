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
)
target_include_directories(eventdb PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(eventdb PRIVATE eventmgr_options)
