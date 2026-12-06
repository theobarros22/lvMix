cmake_minimum_required(VERSION 3.22)
project(lvMix VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

add_subdirectory(engine/session)
add_subdirectory(backends/libobs_probe)
add_subdirectory(backends/gstreamer_probe)

add_executable(test_session_contract
  tests/contract/test_session_contract.cpp
)
target_link_libraries(test_session_contract PRIVATE lvmix_session)

add_test(NAME M0_SessionContract COMMAND test_session_contract)
add_test(NAME M0_LibobsProbe COMMAND libobs_probe)
add_test(NAME M0_GStreamerProbe COMMAND gstreamer_probe)
