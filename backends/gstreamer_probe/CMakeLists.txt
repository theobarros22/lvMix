cmake_minimum_required(VERSION 3.22)

add_executable(gstreamer_probe main.cpp)
target_link_libraries(gstreamer_probe PRIVATE lvmix_session)
target_compile_features(gstreamer_probe PRIVATE cxx_std_20)

find_path(GST_INCLUDE_DIR gst/gst.h HINTS "$ENV{GSTREAMER_1_0_ROOT_MSVC_X86_64}/include/gstreamer-1.0" "C:/gstreamer/1.0/msvc_x86_64/include/gstreamer-1.0")
find_library(GST_LIBRARY gstreamer-1.0 HINTS "$ENV{GSTREAMER_1_0_ROOT_MSVC_X86_64}/lib" "C:/gstreamer/1.0/msvc_x86_64/lib")

if(GST_INCLUDE_DIR AND GST_LIBRARY)
  target_compile_definitions(gstreamer_probe PRIVATE LVMIX_HAS_GSTREAMER=1)
  target_include_directories(gstreamer_probe PRIVATE ${GST_INCLUDE_DIR})
  target_link_libraries(gstreamer_probe PRIVATE ${GST_LIBRARY})
else()
  message(STATUS "GStreamer SDK não encontrado; compilando gstreamer_probe em modo contrato + diagnóstico.")
endif()
