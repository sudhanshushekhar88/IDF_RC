cmake_minimum_required(VERSION 3.21)
project(IDF_FLY_RC VERSION 1.0.0 LANGUAGES C CXX)
include(CTest)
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
 src/OfflineMapController.cpp src/OfflineMapController.h src/MapGeometry.h
 src/TelemetryClient.cpp src/TelemetryClient.h
 src/MavlinkFrameParser.cpp src/MavlinkFrameParser.h
)
qt_add_resources(IDF_FLY_RC "app_resources" PREFIX "/" FILES qml/Main.qml qml/SensorCalibration.qml src/VehicleMap.qml)
target_include_directories(IDF_FLY_RC PRIVATE ${mavlink_c_library_SOURCE_DIR})
target_link_libraries(IDF_FLY_RC PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Multimedia)
if(BUILD_TESTING AND NOT ANDROID AND NOT IOS)
 include(cmake/TelemetryClientTests.cmake)
endif()

if(BUILD_TESTING AND NOT ANDROID AND NOT IOS)
 add_executable(map_geometry_tests tests/map_geometry_tests.cpp)
 target_include_directories(map_geometry_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
 add_test(NAME map_geometry_tests COMMAND map_geometry_tests)
endif()

if(APPLE)
 set_target_properties(IDF_FLY_RC PROPERTIES MACOSX_BUNDLE TRUE)
elseif(WIN32)
 set_target_properties(IDF_FLY_RC PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

if(WIN32)
 qt_generate_deploy_app_script(TARGET IDF_FLY_RC OUTPUT_SCRIPT deploy_script)
 install(TARGETS IDF_FLY_RC RUNTIME DESTINATION .)
 install(SCRIPT ${deploy_script})
elseif(APPLE AND NOT IOS)
 install(TARGETS IDF_FLY_RC BUNDLE DESTINATION .)
endif()
