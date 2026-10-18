cmake_minimum_required (VERSION 3.22)

# MacBook на Apple Silicon. Для Intel-мака: -DCMAKE_OSX_ARCHITECTURES=x86_64
set (CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Архитектура сборки")
set (CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Минимальная macOS")

project (TREMOLOOP VERSION 0.2.0 LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)

# Ядро без JUCE и его проверки — собираются где угодно, даже без звуковой карты
find_package (Threads REQUIRED)
add_library (tremoloop_engine STATIC
    app/Source/audio/Engine.cpp
    app/Source/audio/Chip.cpp
    app/Source/audio/LayerFx.cpp)
target_include_directories (tremoloop_engine PUBLIC app/Source)
target_link_libraries (tremoloop_engine PUBLIC Threads::Threads)

# Логика мини-игры — тоже без JUCE: проходимость проверяет бот
add_library (tremoloop_game STATIC app/Source/game/Runner.cpp)
target_include_directories (tremoloop_game PUBLIC app/Source)

option (TL_BUILD_APP "Собирать приложение (нужен JUCE, скачается сам)" ON)
option (TL_BUILD_TESTS "Собирать проверки ядра" ON)

if (TL_BUILD_TESTS)
    enable_testing()
    add_executable (tremoloop_engine_tests tests/engine_test.cpp)
    target_link_libraries (tremoloop_engine_tests PRIVATE tremoloop_engine tremoloop_game)
    add_test (NAME engine COMMAND tremoloop_engine_tests)
endif()

if (TL_BUILD_APP)
    include (FetchContent)
    set (TL_JUCE_TAG "8.0.4" CACHE STRING "Версия JUCE (тег в github.com/juce-framework/JUCE)")
    FetchContent_Declare (JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG ${TL_JUCE_TAG}
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE)
    FetchContent_MakeAvailable (JUCE)
    add_subdirectory (app)
endif()
