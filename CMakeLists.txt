cmake_minimum_required(VERSION 3.21)
project(ZERO VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.8.3 EXACT REQUIRED COMPONENTS Widgets)

qt_add_executable(ZERO
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/ModulePage.h
    src/ModulePage.cpp
)
target_link_libraries(ZERO PRIVATE Qt6::Widgets)
target_compile_definitions(ZERO PRIVATE ZERO_VERSION="${PROJECT_VERSION}")

if(ANDROID)
    set_target_properties(ZERO PROPERTIES
        QT_ANDROID_PACKAGE_NAME "com.zero.toolbox"
        QT_ANDROID_VERSION_CODE 1
        QT_ANDROID_VERSION_NAME "1.0.0"
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 35
        QT_ANDROID_ABIS "arm64-v8a"
    )
endif()

if(MSVC)
    target_compile_options(ZERO PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(ZERO PRIVATE -Wall -Wextra -Wpedantic)
endif()
