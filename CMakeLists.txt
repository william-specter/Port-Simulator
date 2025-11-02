cmake_minimum_required(VERSION 3.16)

project(PortDynamics VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/ui)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets LinguistTools)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets LinguistTools)

set(TS_FILES PortDynamics_en_US.ts)

set(HEADER_FILES
    include/configurationmanager.hpp
    include/buildconfig.hpp
    include/mainwindow.hpp
)

set(SOURCE_FILES
    src/main.cpp
    src/configurationmanager.cpp
    src/buildconfig.cpp
    src/mainwindow.cpp
)

set(UI_FILES
    ui/mainwindow.ui
)

set(PROJECT_SOURCES
    ${HEADER_FILES}
    ${SOURCE_FILES}
    ${UI_FILES}
    ${TS_FILES}
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    find_package(Qt6 REQUIRED COMPONENTS Core)

    qt_add_executable(PortDynamics
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )

target_include_directories(PortDynamics PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
)

if(MSVC)
    target_compile_options(PortDynamics PRIVATE /W4 /permissive-)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(PortDynamics PRIVATE
        -Wall -Wextra -Wpedantic
        -Wno-unused-parameter  # For unused parameters in slots
    )
endif()

# For development: active contracts
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(PortDynamics PRIVATE CONTRACTS_ACTIVE=1)
else()
    target_compile_definitions(PortDynamics PRIVATE CONTRACTS_ACTIVE=0)
endif()

# Define target properties for Android with Qt 6 as:
#    set_property(TARGET PortDynamics APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation

qt_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
else()
    if(ANDROID)
        add_library(PortDynamics SHARED
            ${PROJECT_SOURCES}
        )
    # Define properties for Android with Qt 5 after find_package() calls as:
    #    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
else()
    add_executable(PortDynamics
        ${PROJECT_SOURCES}
    )
endif()

# Configure include directories for Qt5 too
target_include_directories(PortDynamics PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
)

# Compilation options for Qt5
if(MSVC)
    target_compile_options(PortDynamics PRIVATE /W4 /permissive-)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(PortDynamics PRIVATE
        -Wall -Wextra -Wpedantic
        -Wno-unused-parameter
    )
endif()

# Contracts for Qt5
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(PortDynamics PRIVATE CONTRACTS_ACTIVE=1)
else()
    target_compile_definitions(PortDynamics PRIVATE CONTRACTS_ACTIVE=0)
endif()

qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
endif()

target_link_libraries(PortDynamics PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
target_link_libraries(PortDynamics PRIVATE Qt6::Core)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
    set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.PortDynamics)
endif()
set_target_properties(PortDynamics PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS PortDynamics
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(PortDynamics)
endif()
