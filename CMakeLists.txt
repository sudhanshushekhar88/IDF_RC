cmake_minimum_required(VERSION 3.21)
project(IDF_FLY_RC VERSION 1.0.0 LANGUAGES C CXX)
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
FetchContent_MakeAvailable(mavlink_c_library)
find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 Network Multimedia)
qt_standard_project_setup()
qt_add_executable(IDF_FLY_RC
 src/main.cpp
 src/TelemetryClient.cpp src/TelemetryClient.h
 src/OfflineMapController.cpp src/OfflineMapController.h src/MapGeometry.h
 src/MavlinkFrameParser.cpp src/MavlinkFrameParser.h
)
qt_add_resources(IDF_FLY_RC "app_resources" PREFIX "/" FILES qml/Main.qml qml/SensorCalibration.qml src/VehicleMap.qml)
target_include_directories(IDF_FLY_RC PRIVATE ${mavlink_c_library_SOURCE_DIR})
target_link_libraries(IDF_FLY_RC PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Multimedia)
if(WIN32 OR APPLE)
 qt_generate_deploy_app_script(TARGET IDF_FLY_RC OUTPUT_SCRIPT deploy_script)
 install(TARGETS IDF_FLY_RC BUNDLE DESTINATION . RUNTIME DESTINATION .)
 install(SCRIPT ${deploy_script})
endif()
