cmake_minimum_required(VERSION 3.20)
project(MozaInputProbe LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "MozaInputProbe is a Windows-only DirectInput utility.")
endif()

add_executable(MozaInputProbe main.cpp)
target_compile_features(MozaInputProbe PRIVATE cxx_std_17)
target_compile_definitions(MozaInputProbe PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(MozaInputProbe PRIVATE dinput8 dxguid)
