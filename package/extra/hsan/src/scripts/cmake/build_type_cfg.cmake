
if (CMAKE_BUILD_TYPE STREQUAL "release")
    set(CONFIG_GLB_VER_TYPE "release")
    set(CONFIG_BOOT_VER_TYPE "debug")
    set(CONFIG_KERNEL_VER_TYPE "release")
    set(CONFIG_SDK_VER_TYPE "release")
    set(CONFIG_HGW_VER_TYPE "release")
    # the others follow the default
elseif (CMAKE_BUILD_TYPE STREQUAL "debug")
    # overlay the default config
    set(CONFIG_GLB_VER_TYPE "debug")
    set(CONFIG_BOOT_VER_TYPE "debug")
    set(CONFIG_KERNEL_VER_TYPE "debug")
    set(CONFIG_SDK_VER_TYPE "debug")
    set(CONFIG_HGW_VER_TYPE "debug")
elseif (CMAKE_BUILD_TYPE STREQUAL "turbo")
    # overlay the default config
    set(CONFIG_GLB_VER_TYPE "turbo")
    set(CONFIG_BOOT_VER_TYPE "turbo")
    set(CONFIG_KERNEL_VER_TYPE "turbo")
    set(CONFIG_SDK_VER_TYPE "turbo")
    set(CONFIG_HGW_VER_TYPE "turbo")
elseif (CMAKE_BUILD_TYPE STREQUAL "user")
    set(CONFIG_GLB_VER_TYPE "release")
    set(CONFIG_BOOT_VER_TYPE "release")
    set(CONFIG_KERNEL_VER_TYPE "release")
    set(CONFIG_SDK_VER_TYPE "release")
    set(CONFIG_HGW_VER_TYPE "release")
    # the others follow the default
endif()

if ((CMAKE_BUILD_TYPE STREQUAL "debug") AND (CONFIG_RELEASE_VERSION MATCHES "inner_sdk"))
    # inner_sdk ver must be "release" while publishing based on the "debug" dir, even if CMAKE_BUILD_TYPE is "debug"
    set(CONFIG_SDK_VER_TYPE "release")
endif()

if (EXISTS ${CONFIG_INTERNAL_BIN_DIR})
    set(CONFIG_BUILD_CLIENT ON)
endif()
