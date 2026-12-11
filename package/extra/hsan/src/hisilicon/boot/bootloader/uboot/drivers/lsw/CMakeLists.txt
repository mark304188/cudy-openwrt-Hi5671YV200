include_directories(include)
include_directories(../net/include)

if(NEW_CIE_CLI)
	target_include_directories(${CUSTOM_PROJECT_TARGET} PRIVATE include)
endif()

if(CONFIG_UBOOT_LSW_PSA)
add_subdirectory(psa)
endif()

if(CONFIG_UBOOT_LSW_PFE)
add_subdirectory(pfe)
endif()

if(CONFIG_UBOOT_LSW_DP)
add_subdirectory(dp)
endif()
