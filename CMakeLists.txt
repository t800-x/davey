cmake_minimum_required(VERSION 3.20)

project(davey
    VERSION 0.1.0
    DESCRIPTION "Davey Qt6 QProxyStyle plugin for Linux/KDE"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

option(BUILD_TESTING "Build unit tests" ON)
option(BUILD_PREVIEW "Build standalone widget preview application" ON)

find_package(ECM 6.0.0 QUIET NO_MODULE)
if(ECM_FOUND)
    list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
    include(KDEInstallDirs)
    include(KDECMakeSettings)
    include(KDECompilerSettings NO_POLICY_SCOPE)
else()
    include(GNUInstallDirs)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(KF6WindowSystem REQUIRED)

add_subdirectory(src)

if(BUILD_TESTING)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()

find_program(QMAKE6_EXECUTABLE NAMES qmake6 qmake-qt6 qmake)
if(QMAKE6_EXECUTABLE)
    execute_process(
        COMMAND "${QMAKE6_EXECUTABLE}" -query QT_INSTALL_PLUGINS
        OUTPUT_VARIABLE QT_INSTALL_PLUGINS
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    set(DAVEY_STYLE_INSTALL_DIR "${QT_INSTALL_PLUGINS}/styles")
else()
    set(DAVEY_STYLE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/qt6/plugins/styles")
endif()
