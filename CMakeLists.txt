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

add_executable(arsenal src/arsenal.cpp)
add_library(model src/weapon.cpp src/game.cpp src/combat.cpp)
target_include_directories(model PUBLIC src)
target_link_libraries(arsenal PRIVATE model)

enable_testing()
add_executable(weapon_test tests/weapon_test.cpp)
target_link_libraries(weapon_test PRIVATE model)
add_test(NAME weapons COMMAND weapon_test)

add_executable(profile_parser EXCLUDE_FROM_ALL tests/profile.cpp)
target_link_libraries(profile_parser PRIVATE model)

add_executable(game_test tests/game_test.cpp)
target_link_libraries(game_test PRIVATE model)
add_test(NAME simulation COMMAND game_test)

add_executable(combat_test tests/combat_test.cpp)
target_link_libraries(combat_test PRIVATE model)
add_test(NAME waves COMMAND combat_test)

option(BUILD_GAME "Build the raylib window" ON)
if(BUILD_GAME)
    find_package(raylib CONFIG QUIET)
    if(NOT TARGET raylib)
        include(FetchContent)
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git
                             GIT_TAG 5.5 GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(raylib)
    endif()
    add_executable(drift MACOSX_BUNDLE src/main.cpp src/view.cpp)
    if(APPLE)
        set_target_properties(drift PROPERTIES OUTPUT_NAME "Drift"
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.antonyatsinovich.drift")
    endif()
    target_link_libraries(drift PRIVATE model raylib)
    add_custom_command(TARGET drift POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:drift>/data"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/data/weapons.txt"
                "$<TARGET_FILE_DIR:drift>/data/weapons.txt" VERBATIM)
    target_compile_definitions(drift PRIVATE DRIFT_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")

    add_executable(screens EXCLUDE_FROM_ALL tests/screens.cpp src/view.cpp)
    target_link_libraries(screens PRIVATE model raylib)
endif()

add_executable(defense_test tests/defense_test.cpp)
target_link_libraries(defense_test PRIVATE model)
foreach(scenario valid grid syntax numbers separators stream battle carry limits rewards)
    add_test(NAME defense.${scenario} COMMAND defense_test ${scenario})
endforeach()
foreach(scenario stdin file invalid missing default)
    add_test(NAME cli.${scenario} COMMAND ${CMAKE_COMMAND} -DAPP=$<TARGET_FILE:arsenal>
             -DCASE=${scenario} -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake)
endforeach()
