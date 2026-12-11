set(CMAKE_C_COMPILER ${CROSS_COMPILE_DIR}/bin/arm-linux-musleabi-gcc)
set(CMAKE_AR ${CROSS_COMPILE_DIR}/bin/arm-linux-musleabi-ar)
set(CMAKE_C_ARCHIVE_CREATE "<CMAKE_AR> cr <TARGET> <OBJECTS>")
set(CMAKE_LINKER ${CROSS_COMPILE_DIR}/bin/arm-linux-musleabi-ld)
set(CMAKE_OBJ ${CROSS_COMPILE_DIR}/bin/arm-linux-musleabi-objcopy)
set(CMAKE_ASM_COMPILER ${CROSS_COMPILE_DIR}/bin/arm-linux-musleabi-gcc)

include_directories(${CROSS_COMPILE_DIR}/lib/gcc/arm-linux-musleabi/7.3.0/include)
include_directories(${CROSS_COMPILE_DIR}/sysroot/usr/include)
