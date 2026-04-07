cmake_minimum_required(VERSION 3.26)
project(Oscilla LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 COMPONENTS
    Core
    Gui
    Widgets
    Charts
    SerialPort
    REQUIRED
)

add_subdirectory(base)
add_subdirectory(ui)

add_executable(oscilla main.cpp)
target_link_libraries(oscilla
    PRIVATE
        oscilla_ui
        oscilla_base
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
)
