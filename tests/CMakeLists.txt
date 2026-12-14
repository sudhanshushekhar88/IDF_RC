cmake_minimum_required(VERSION 3.21)
project(IDF_MAVLink_CRC_Tests LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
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
add_executable(mavlink_crc_tests mavlink_crc_tests.cpp ../src/MavlinkFrameParser.cpp)
target_include_directories(mavlink_crc_tests PRIVATE ${mavlink_c_library_SOURCE_DIR} ../src)
enable_testing()
add_test(NAME mavlink_crc_tests COMMAND mavlink_crc_tests)
