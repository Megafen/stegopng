cmake_minimum_required(VERSION 3.21)
project(StegoPixel VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(STEGO_PIXEL_SOURCES
    app/src/ImagePreview.cpp
    app/src/MainWindow.cpp
    app/src/StegoEngine.cpp
    app/src/main.cpp
)

set(STEGO_PIXEL_HEADERS
    app/include/ImagePreview.h
    app/include/MainWindow.h
    app/include/StegoEngine.h
)

qt_add_executable(StegoPixel
    ${STEGO_PIXEL_SOURCES}
    ${STEGO_PIXEL_HEADERS}
)

target_include_directories(StegoPixel
    PRIVATE
        app/include
)

target_link_libraries(StegoPixel
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
)

target_compile_features(StegoPixel PRIVATE cxx_std_20)

if(WIN32)
    set_target_properties(StegoPixel PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
