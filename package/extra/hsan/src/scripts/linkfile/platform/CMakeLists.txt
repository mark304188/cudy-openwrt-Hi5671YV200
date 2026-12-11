cmake_minimum_required(VERSION 3.13)

project(PLATFORM)

add_subdirectory(local)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/center)
    add_subdirectory(center)
endif()