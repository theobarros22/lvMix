cmake_minimum_required(VERSION 3.22)

add_library(lvmix_session STATIC
  src/session_controller.cpp
)

target_include_directories(lvmix_session
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(lvmix_session PUBLIC cxx_std_20)
