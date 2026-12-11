target_include_directories(${CUSTOM_PROJECT_TARGET} PRIVATE .)

if(CONFIG_UBOOT_NET_SUPPORT_EXTETH)
if(CONFIG_UBOOT_NET_SERDES_PONLINK10T28V1)
	add_subdirectory(ponlink10t28v1)
endif()

set(LIST_SOURCES
	hi_serdes.c
	ponlink_pub.c
)
endif()

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)

