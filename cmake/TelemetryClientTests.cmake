find_package(Qt6 6.5 REQUIRED COMPONENTS Test)

add_executable(telemetry_client_tests
    ${CMAKE_SOURCE_DIR}/tests/telemetry_client_tests.cpp
    ${CMAKE_SOURCE_DIR}/src/TelemetryClient.cpp
    ${CMAKE_SOURCE_DIR}/src/TelemetryClient.h
    ${CMAKE_SOURCE_DIR}/src/MavlinkFrameParser.cpp
    ${CMAKE_SOURCE_DIR}/src/MavlinkFrameParser.h
)

target_include_directories(telemetry_client_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${mavlink_c_library_SOURCE_DIR}
)

target_link_libraries(telemetry_client_tests PRIVATE
    Qt6::Core
    Qt6::Network
    Qt6::Test
)

add_test(NAME telemetry_client_tests COMMAND telemetry_client_tests)
