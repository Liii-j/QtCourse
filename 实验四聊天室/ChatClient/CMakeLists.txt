cmake_minimum_required(VERSION 3.16)

project(ChatClient LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

qt_add_executable(ChatClient WIN32
    main.cpp
    mainwindow.cpp mainwindow.h mainwindow.ui
)

set_target_properties(ChatClient PROPERTIES
    AUTOGEN_BUILD_DIR "D:/QtBuild/ChatClient_autogen"
)

target_link_libraries(ChatClient PRIVATE Qt6::Widgets Qt6::Network)
