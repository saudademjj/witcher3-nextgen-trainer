cmake_minimum_required(VERSION 3.16)
project(Witcher3NextGenTrainer VERSION 3.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(trainer_core INTERFACE)
target_include_directories(trainer_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(WIN32)
    add_executable(Witcher3_NextGen_Trainer WIN32
        src/main.cpp
        app.manifest
    )
    target_link_libraries(Witcher3_NextGen_Trainer PRIVATE
        trainer_core
        comctl32
        comdlg32
        dwmapi
        user32
        gdi32
        shell32
        advapi32
    )
    target_compile_definitions(Witcher3_NextGen_Trainer PRIVATE
        UNICODE
        _UNICODE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
    if(MSVC)
        target_compile_options(Witcher3_NextGen_Trainer PRIVATE /W4 /WX /utf-8)
    else()
        target_compile_options(Witcher3_NextGen_Trainer PRIVATE -Wall -Wextra -Werror)
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(test_core tests/test_core.cpp)
    target_link_libraries(test_core PRIVATE trainer_core)
    if(MSVC)
        target_compile_options(test_core PRIVATE /W4 /WX /utf-8)
    else()
        target_compile_options(test_core PRIVATE -Wall -Wextra -Werror)
    endif()
    add_test(NAME core_unit_tests COMMAND test_core)
endif()
