# If you want to modify this file
# Please edit @THIS_FILE@

add_library(_a_securec INTERFACE)
add_library(_u_securec INTERFACE)
target_sources(_u_securec INTERFACE
    src/vscanf_s.c
    src/vfscanf_s.c
    src/fscanf_s.c
)
target_sources(_a_securec INTERFACE
    src/memcpy_s.c
    src/memmove_s.c
    src/memset_s.c
    src/securecutil.c
    src/strcat_s.c
    src/strcpy_s.c
    src/strncat_s.c
    src/strncpy_s.c
    src/sprintf_s.c
    src/vsprintf_s.c
    src/snprintf_s.c
    src/vsnprintf_s.c
    src/secureprintoutput_a.c
    src/sscanf_s.c
    src/vsscanf_s.c
    src/secureinput_a.c
    src/strtok_s.c
)
target_include_directories(_a_securec INTERFACE
    src
    include
)

if(CONFIG_LINUX_APP_SECURE_C)
    add_subdirectory(uspace)
endif()
if(CONFIG_LINUX_DRV_SECURE_C)
    add_subdirectory(kspace)
endif()
