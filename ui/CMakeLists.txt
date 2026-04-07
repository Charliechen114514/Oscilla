set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/forms)

set(UI_FORMS
    forms/plot_widget.ui
    forms/main_window.ui
)

set(UI_RESOURCES
    res/resources.qrc
)

add_library(oscilla_ui STATIC
    plot_widget.cpp
    main_window.cpp
    ${UI_FORMS}
    ${UI_RESOURCES}
)

target_include_directories(oscilla_ui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_include_directories(oscilla_ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../math
)

target_link_libraries(oscilla_ui
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Charts
        Qt6::SerialPort
        oscilla_base
)
