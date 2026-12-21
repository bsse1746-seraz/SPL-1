cmake_minimum_required(VERSION 3.16)
project(TimeTableX LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(timetablex_core STATIC
    src/app/SchedulingService.cpp
    src/app/MakeupService.cpp
    src/core/Scheduler.cpp
    src/core/SchedulingRules.cpp
    src/core/SessionGenerator.cpp
    src/core/Validator.cpp
    src/core/PreferenceScorer.cpp
    src/data/DemoData.cpp
    src/io/TimetableCsv.cpp
    src/io/DepartmentCsv.cpp
)
target_include_directories(timetablex_core PUBLIC include)

add_executable(timetablex
    src/main.cpp
    src/cli/Console.cpp
    tests/SelfTests.cpp
    tests/PreferenceTests.cpp
    tests/ValidationTests.cpp
    tests/DepartmentTests.cpp
    tests/SearchTests.cpp
    tests/MakeupTests.cpp
)
target_include_directories(timetablex PRIVATE tests)
target_link_libraries(timetablex PRIVATE timetablex_core)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(timetablex_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(timetablex PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_test(NAME timetablex_self_tests COMMAND timetablex --test)
endif()

option(TIMETABLEX_BUILD_GUI "Build the Qt desktop application" OFF)
if(TIMETABLEX_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    add_executable(timetablex_gui WIN32
        src/gui/main.cpp
        src/gui/MainWindow.cpp
        src/gui/MainWindow.hpp
    )
    target_link_libraries(timetablex_gui PRIVATE timetablex_core Qt6::Widgets)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(timetablex_gui PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()
