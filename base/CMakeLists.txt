set(CMAKE_AUTOMOC ON)

add_library(oscilla_base STATIC
    serial_manager.cpp
)

target_include_directories(oscilla_base PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(oscilla_base
    PUBLIC
        Qt6::Core
        Qt6::SerialPort
)
