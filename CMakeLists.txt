cmake_minimum_required(VERSION 3.16)

project(NanoPicture VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets)

add_executable(NanoPicture WIN32
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/CompareImageWidget.h
    src/CompareImageWidget.cpp
)

target_compile_features(NanoPicture PRIVATE cxx_std_17)
target_link_libraries(NanoPicture PRIVATE Qt5::Widgets)

if(WIN32 AND TARGET Qt5::WinMain)
    target_link_libraries(NanoPicture PRIVATE Qt5::WinMain)
endif()

if(MSVC)
    target_compile_options(NanoPicture PRIVATE /utf-8)
endif()

if(WIN32)
    get_target_property(QT_QMAKE_EXECUTABLE Qt5::qmake IMPORTED_LOCATION)
    get_filename_component(QT_BIN_DIR "${QT_QMAKE_EXECUTABLE}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_BIN_DIR}")

    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET NanoPicture POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                    --no-translations
                    --no-system-d3d-compiler
                    "$<TARGET_FILE:NanoPicture>"
            COMMENT "Deploying Qt runtime and image plugins"
        )
    endif()
endif()
