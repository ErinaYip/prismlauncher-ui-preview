cmake_minimum_required(VERSION 3.25)
project(prismlauncher_ui_preview LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(prismlauncher_ui_preview WIN32 MACOSX_BUNDLE
    main.cpp
    PreviewMainWindow.cpp
    PreviewMainWindow.h
    ui/widgets/WideBar.cpp
    ui/widgets/WideBar.h
    ui/MainWindow.ui
)

target_include_directories(prismlauncher_ui_preview PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/ui
    ${CMAKE_CURRENT_LIST_DIR}/ui/widgets
)

target_link_libraries(prismlauncher_ui_preview PRIVATE Qt6::Widgets)

set_target_properties(prismlauncher_ui_preview PROPERTIES
    AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_LIST_DIR}/ui"
    OUTPUT_NAME "prismlauncher-ui-preview"
)
