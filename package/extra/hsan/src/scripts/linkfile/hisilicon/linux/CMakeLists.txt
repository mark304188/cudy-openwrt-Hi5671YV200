cmake_minimum_required(VERSION 3.13)

project(LINUX_SDK)

add_custom_target(build_hisilicon_linux)

add_subdirectory(drivers)

add_subdirectory(service)

release_self()