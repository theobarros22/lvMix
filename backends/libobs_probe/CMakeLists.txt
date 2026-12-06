cmake_minimum_required(VERSION 3.22)

add_executable(libobs_probe main.cpp)
target_link_libraries(libobs_probe PRIVATE lvmix_session)
target_compile_features(libobs_probe PRIVATE cxx_std_20)

find_path(LIBOBS_INCLUDE_DIR obs.h HINTS "$ENV{OBS_DEV_DIR}/include" "C:/Program Files/obs-studio/include")
find_library(LIBOBS_LIBRARY obs HINTS "$ENV{OBS_DEV_DIR}/lib" "C:/Program Files/obs-studio/bin/64bit")

if(LIBOBS_INCLUDE_DIR AND LIBOBS_LIBRARY)
  target_compile_definitions(libobs_probe PRIVATE LVMIX_HAS_LIBOBS=1)
  target_include_directories(libobs_probe PRIVATE ${LIBOBS_INCLUDE_DIR})
  target_link_libraries(libobs_probe PRIVATE ${LIBOBS_LIBRARY})
else()
  message(STATUS "libobs SDK não encontrado; compilando libobs_probe em modo contrato + diagnóstico.")
endif()
