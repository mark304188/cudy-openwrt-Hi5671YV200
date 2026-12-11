set(LIST_SOURCES
	ponlink10t28v1_drv.c
	ponlink10t28v1_init.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)