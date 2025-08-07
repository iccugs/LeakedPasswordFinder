cmake_minimum_required(VERSION 3.16)

project(LeakedPasswordFinder VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        json.hpp
)

# Add the resource file separately
qt_add_resources(LeakedPasswordFinder_RESOURCES resources.qrc)

# Set the application icon for Windows executable
set(APP_ICON_RESOURCE "${CMAKE_CURRENT_SOURCE_DIR}/app_icon.rc")

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(LeakedPasswordFinder
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        ${LeakedPasswordFinder_RESOURCES}
        ${APP_ICON_RESOURCE}
    )
else()
    if(ANDROID)
        add_library(LeakedPasswordFinder SHARED
            ${PROJECT_SOURCES}
            ${LeakedPasswordFinder_RESOURCES}
        )
    else()
        add_executable(LeakedPasswordFinder
            ${PROJECT_SOURCES}
            ${LeakedPasswordFinder_RESOURCES}
            ${APP_ICON_RESOURCE}
        )
    endif()
endif()

target_link_libraries(LeakedPasswordFinder PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Network)

set_target_properties(LeakedPasswordFinder PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

# Install target for different systems
include(GNUInstallDirs)
install(TARGETS LeakedPasswordFinder
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Finalize executable for Qt 6
if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(LeakedPasswordFinder)
endif()
