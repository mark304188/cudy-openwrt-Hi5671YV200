if(CONFIG_UBOOT_NET_SUPPORT_EXTETH)
set(LIST_SOURCES
	hi_pcs.c
	hi_pcs_hw.c
)
endif()
target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)