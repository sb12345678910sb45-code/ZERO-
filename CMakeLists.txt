cmake_minimum_required(VERSION 3.21)
project(ZERO VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Qt 6.9.3 adds the supported CMake property for setting the Android launcher icon.
find_package(Qt6 6.9.3 EXACT REQUIRED COMPONENTS Widgets Network)

include(FetchContent)
set(CAPSTONE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CAPSTONE_BUILD_CSTOOL OFF CACHE BOOL "" FORCE)
set(BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CAPSTONE_ARCHITECTURE_DEFAULT OFF CACHE BOOL "" FORCE)
set(CAPSTONE_X86_SUPPORT ON CACHE BOOL "" FORCE)
set(CAPSTONE_ARM_SUPPORT ON CACHE BOOL "" FORCE)
set(CAPSTONE_ARM64_SUPPORT ON CACHE BOOL "" FORCE)
FetchContent_Declare(capstone
    URL https://github.com/capstone-engine/capstone/archive/refs/tags/5.0.6.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(capstone)


qt_add_executable(ZERO
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/ModulePage.h
    src/ModulePage.cpp
    src/AdbClient.h
    src/AdbClient.cpp
    src/StaticAnalyzer.h
    src/StaticAnalyzer.cpp
)
target_link_libraries(ZERO PRIVATE Qt6::Widgets Qt6::Network capstone_static)
if(ANDROID)
    set(YARA_ANDROID_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/yara-android")
    target_include_directories(ZERO PRIVATE "${YARA_ANDROID_ROOT}/include")
    target_link_libraries(ZERO PRIVATE "${YARA_ANDROID_ROOT}/lib/libyara.a" z m)
    target_compile_definitions(ZERO PRIVATE ZERO_HAS_YARA=1)
endif()

target_compile_definitions(ZERO PRIVATE ZERO_VERSION="${PROJECT_VERSION}")

if(ANDROID)
    set_target_properties(ZERO PROPERTIES
        QT_ANDROID_PACKAGE_NAME "com.zero.toolbox"
        QT_ANDROID_APP_NAME "ZERO"
        QT_ANDROID_APP_ICON "@drawable/ic_launcher"
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_VERSION_CODE 3
        QT_ANDROID_VERSION_NAME "2.0.0"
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
