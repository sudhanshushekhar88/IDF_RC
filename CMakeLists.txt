cmake_minimum_required(VERSION 3.21)
project(IDF_FLY_RC VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
include(FetchContent)
FetchContent_Declare(mavlink_c_library
 GIT_REPOSITORY https://github.com/mavlink/c_library_v2.git
 GIT_TAG master
 GIT_SHALLOW TRUE
)
FetchContent_GetProperties(mavlink_c_library)
if(NOT mavlink_c_library_POPULATED)
 FetchContent_Populate(mavlink_c_library)
endif()
find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 Network Multimedia)
qt_standard_project_setup()
qt_add_executable(IDF_FLY_RC
 src/main.cpp
 src/TelemetryClient.cpp src/TelemetryClient.h
 src/MavlinkFrameParser.cpp src/MavlinkFrameParser.h
)
qt_add_resources(IDF_FLY_RC "app_resources" PREFIX "/" FILES qml/Main.qml qml/SensorCalibration.qml)
target_include_directories(IDF_FLY_RC PRIVATE ${mavlink_c_library_SOURCE_DIR})
target_link_libraries(IDF_FLY_RC PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Multimedia)
