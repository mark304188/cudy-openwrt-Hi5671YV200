if(CONFIG_COMPONENT_HICAFBB STREQUAL ON)
    add_subdirectory(hicfbb)
endif()

if(CONFIG_COMPONENT_FBB STREQUAL ON)
    add_subdirectory(fbb)
endif()
