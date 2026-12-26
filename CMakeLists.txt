cmake_minimum_required(VERSION 3.24)
project(DesktopFlow VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Sql Concurrent)

add_executable(DesktopFlow WIN32 src/flow.rc src/main.cpp src/DesktopHost.cpp src/DesktopHost.h src/MindMap.cpp src/MindMap.h src/Wallpaper.cpp src/CrashHandler.cpp)
target_link_libraries(DesktopFlow PRIVATE Qt6::Widgets Qt6::Sql Qt6::Concurrent user32 dbghelp)
target_compile_definitions(DesktopFlow PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
if(MSVC)
    target_compile_options(DesktopFlow PRIVATE /utf-8 /W4 /permissive-)
endif()
qt_add_resources(DesktopFlow "art" PREFIX "/" FILES src/flow.png)
