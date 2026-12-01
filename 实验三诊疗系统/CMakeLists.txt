cmake_minimum_required(VERSION 3.16)

project(HospitalSys VERSION 1.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

qt_add_executable(HospitalSys WIN32
    main.cpp
    appinfo.h
    databasemanager.h   databasemanager.cpp
    patienttablemodel.h patienttablemodel.cpp
    spinboxdelegate.h   spinboxdelegate.cpp
    historydialog.h     historydialog.cpp
    mainwindow.h        mainwindow.cpp     mainwindow.ui
    editpatientdialog.h editpatientdialog.cpp editpatientdialog.ui
)

target_link_libraries(HospitalSys PRIVATE Qt6::Widgets Qt6::Sql)

set_target_properties(HospitalSys PROPERTIES
    AUTOGEN_BUILD_DIR "D:/QtBuild/HospitalSys_autogen"
)

set_target_properties(HospitalSys PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)
