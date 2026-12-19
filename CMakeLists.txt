cmake_minimum_required(VERSION 3.19)
project(Game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network Test)

qt_standard_project_setup()

# 1. Динамическая библиотека (Доп. 2)
add_library(GameLogic SHARED
    gamelogic.h
    gamelogic.cpp
)
set_target_properties(GameLogic PROPERTIES PREFIX "")
target_link_libraries(GameLogic PRIVATE Qt6::Core)

# 2. Основное приложение (Доп. 4 и 5)
qt_add_executable(Game
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)
target_link_libraries(Game
    PRIVATE
        Qt6::Core
        Qt6::Widgets
        Qt6::Network
)
if(WIN32)
    target_link_libraries(Game PRIVATE winmm)
endif()
add_dependencies(Game GameLogic)

# 3. Unit-тесты (Доп. 3)
qt_add_executable(GameTests
    tests.cpp
)
target_link_libraries(GameTests
    PRIVATE
        Qt6::Core
        Qt6::Test
        GameLogic
)

enable_testing()
add_test(NAME GameLogicTests COMMAND GameTests)
qt_add_resources(Game "sounds"
    PREFIX "/"
    FILES
        win.wav
)
