cmake_minimum_required(VERSION 3.16)

project(ChatServer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

qt_add_executable(ChatServer WIN32
    main.cpp
    mainwindow.cpp mainwindow.h mainwindow.ui
    chatserver.h
    clientworker.cpp clientworker.h
)

# AUTOMOC/AUTOUIC 的输出目录必须是纯英文路径（源码目录含中文）
set_target_properties(ChatServer PROPERTIES
    AUTOGEN_BUILD_DIR "D:/QtBuild/ChatServer_autogen"
)

target_link_libraries(ChatServer PRIVATE Qt6::Widgets Qt6::Network)
