if(NOT NEW_CIE_CLI)
include(${CMAKE_SOURCE_DIR}/cmake/cmake_config/hi-uboot-config-armv7.cmake)
include(${CMAKE_SOURCE_DIR}/cmake/cmake_toolchain/hi-uboot-toolchain-gcc.cmake)

else()
set(CONFIG_FILE ${CONFIG_CHIP_NAME}_defconfig)
include(${CONFIG_CMAKE_DIR}/toolchains/${CONFIG_TOOLCHAIN_UBOOT}.cmake)

endif()