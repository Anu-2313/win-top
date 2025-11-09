cmake_minimum_required(VERSION 3.16)
project(win_top LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_definitions(-DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601)

add_executable(win_top
    src/main.cpp
    src/core/AppController.cpp
    src/collect/SystemCollector.cpp
    src/collect/ProcessCollector.cpp
    src/ui/ConsoleRenderer.cpp
)

target_include_directories(win_top PRIVATE src)

if (MSVC)
  target_compile_options(win_top PRIVATE /W4 /permissive-)
else()
  target_compile_options(win_top PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Link Windows libraries
if (WIN32)
  target_link_libraries(win_top PRIVATE Psapi)
endif()
