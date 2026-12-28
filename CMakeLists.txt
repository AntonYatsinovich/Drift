cmake_minimum_required(VERSION 3.20)
project(Drift LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(model src/weapon.cpp src/game.cpp src/combat.cpp src/arsenal.cpp src/settings.cpp)
target_include_directories(model PUBLIC src)
add_executable(arsenal src/arsenal_main.cpp)
target_link_libraries(arsenal PRIVATE model)

# Одна реализация сценариев для игрового окна и запуска без графики.
add_library(checks tests/weapon_test.cpp tests/game_test.cpp tests/combat_test.cpp
                   tests/defense_test.cpp tests/cli_cases.cpp tests/test_run.cpp)
target_include_directories(checks PUBLIC tests)
target_link_libraries(checks PUBLIC model)
add_executable(defense_test tests/runner.cpp)
target_compile_definitions(defense_test PRIVATE DRIFT_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
target_link_libraries(defense_test PRIVATE checks)
enable_testing()
foreach(scenario weapons simulation waves)
    add_test(NAME ${scenario} COMMAND defense_test ${scenario})
endforeach()

add_executable(profile_parser EXCLUDE_FROM_ALL tests/profile.cpp)
target_link_libraries(profile_parser PRIVATE model)

option(BUILD_GAME "Build the raylib window" ON)
option(DRIFT_PORTABLE "Read configuration files only from the packaged game" OFF)
if(BUILD_GAME)
    find_package(raylib CONFIG QUIET)
    if(NOT TARGET raylib)
        enable_language(C)
        include(FetchContent)
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git
                             GIT_TAG 6.0 GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(raylib)
    endif()
    add_executable(drift MACOSX_BUNDLE src/main.cpp src/view.cpp)
    if(APPLE)
        set_target_properties(drift PROPERTIES OUTPUT_NAME "Drift"
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.antonyatsinovich.drift")
    endif()
    target_link_libraries(drift PRIVATE checks raylib)
    if(MSVC)
        target_link_options(drift PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    endif()
    if(NOT DRIFT_PORTABLE)
        target_compile_definitions(drift PRIVATE DRIFT_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
    endif()
    if(APPLE)
        set(resources data/weapons.txt data/test-weapon.txt)
        set_source_files_properties(${resources} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/data)
        target_sources(drift PRIVATE ${resources})
    else()
        # При изменении данных обновить копии даже без изменений исходников C++.
        set_property(TARGET drift APPEND PROPERTY LINK_DEPENDS
                     "${CMAKE_CURRENT_SOURCE_DIR}/data/weapons.txt"
                     "${CMAKE_CURRENT_SOURCE_DIR}/data/test-weapon.txt")
        add_custom_command(TARGET drift POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:drift>/data"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/data/weapons.txt"
                    "$<TARGET_FILE_DIR:drift>/data/weapons.txt"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/data/test-weapon.txt"
                    "$<TARGET_FILE_DIR:drift>/data/test-weapon.txt" VERBATIM)
    endif()

    add_executable(screens EXCLUDE_FROM_ALL tests/screens.cpp src/view.cpp)
    target_link_libraries(screens PRIVATE checks raylib)
endif()

foreach(scenario valid grid syntax numbers separators stream battle carry limits rewards)
    add_test(NAME defense.${scenario} COMMAND defense_test ${scenario})
endforeach()
foreach(scenario stdin file invalid missing default)
    add_test(NAME cli.${scenario} COMMAND ${CMAKE_COMMAND} -DAPP=$<TARGET_FILE:arsenal>
             -DCASE=${scenario} -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake)
endforeach()
