# Консольний застосунок — використовує лише публічний інтерфейс бібліотек
add_executable(event_manager
    main.cpp
)
target_link_libraries(event_manager PRIVATE eventdb eventmgr_options)
