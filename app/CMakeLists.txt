# Консольний застосунок — використовує лише публічний інтерфейс бібліотек
add_executable(event_manager
    main.cpp
    ConsoleIO.h
    ConsoleIO.cpp
    ConsoleApp.h
    ConsoleApp.cpp
    SampleData.h
    SampleData.cpp
)
target_link_libraries(event_manager PRIVATE eventcore eventmgr_options)
