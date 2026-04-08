cmake_minimum_required(VERSION 3.26)

project(QtExe)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)


include_directories(
        ${CMAKE_SOURCE_DIR}/Users/QtUI/inc
        ${CMAKE_SOURCE_DIR}/Users
)

find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        Charts
        SerialPort
        REQUIRED)

add_executable(QtExe Users/main.cpp
        Users/QtUI/src/oplotwidget.cpp
        Users/QtUI/inc/oplotwidget.h
        Users/QtUI/ui/oplotwidget.ui
        Users/QtUI/src/ovamainwindow.cpp
        Users/QtUI/inc/ovamainwindow.h
        Users/QtUI/ui/ovamainwindow.ui
        Users/OFilter.hpp
        Users/complex.hpp
        Users/dsp.hpp
        Users/OFit.hpp
        Users/OCross.hpp
        Users/discrete_curve.hpp
        Users/QtUI/res/resources.qrc
)

#if (WIN32)
#    set_target_properties(QtExe PROPERTIES WIN32_EXECUTABLE TRUE)
#endif ()

target_link_libraries(QtExe
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Charts
        Qt6::SerialPort
)

