cmake_minimum_required(VERSION 3.22)
project(GroundStationQt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network)
find_package(Qt6 COMPONENTS SerialPort QUIET)

add_executable(GroundStationQt
    src/main.cpp
    src/GroundStationWindow.h
    src/GroundStationWindow.cpp
    src/FieldMapWidget.h
    src/FieldMapWidget.cpp
    src/TelemetryTypes.h
    src/TelemetryTypes.cpp
    src/UgvTelemetryLink.h
    src/UgvTelemetryLink.cpp
    src/UavTcpClient.h
    src/UavTcpClient.cpp
)

target_include_directories(GroundStationQt PRIVATE src)

target_link_libraries(GroundStationQt PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
)

if(TARGET Qt6::SerialPort)
    target_compile_definitions(GroundStationQt PRIVATE GCS_HAS_QT_SERIALPORT=1)
    target_link_libraries(GroundStationQt PRIVATE Qt6::SerialPort)
endif()

