function(release_self)
    string(REPLACE "${ROOT_DIR}" "${CONFIG_RELEASE_DIR}" RELEASE_TARGET ${CMAKE_CURRENT_SOURCE_DIR})
    string(REPLACE "${ROOT_DIR}" "" RELATIVELY_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    string(REPLACE "/" "_" _TARGET_ "${RELATIVELY_DIR}")
    add_custom_target(release_${_TARGET_}
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt ${RELEASE_TARGET}/CMakeLists.txt
        COMMENT "install ${RELEASE_TARGET}/CMakeLists.txt"
    )
    add_dependencies(release_all release_${_TARGET_})
endfunction()

function(release_self_dir)
    string(REPLACE "${ROOT_DIR}" "${CONFIG_RELEASE_DIR}" RELEASE_TARGET "${CMAKE_CURRENT_SOURCE_DIR}")
    string(REPLACE "${ROOT_DIR}" "" RELATIVELY_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    string(REPLACE "/" "_" _TARGET_ "${RELATIVELY_DIR}")
    add_custom_target(release_${_TARGET_}_dir
        COMMAND ${CMAKE_COMMAND} -E make_directory ${RELEASE_TARGET}/${DIR_}
        COMMAND rsync -a --exclude '.git' ${CMAKE_CURRENT_SOURCE_DIR}/${DIR_}/ ${RELEASE_TARGET}/${DIR_}/
        COMMENT "install ${CMAKE_CURRENT_SOURCE_DIR} to ${RELEASE_TARGET}."
    )
    add_dependencies(release_all release_${_TARGET_}_dir)
endfunction()

function(release_dir)
    string(REPLACE "${ROOT_DIR}" "${CONFIG_RELEASE_DIR}" RELEASE_TARGET "${CMAKE_CURRENT_SOURCE_DIR}")
    string(REPLACE "${ROOT_DIR}" "" RELATIVELY_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    string(REPLACE "/" "_" _TARGET_ "${RELATIVELY_DIR}")

    foreach(DIR_ ${ARGV})
        string(REPLACE "/" "_" DIR "${DIR_}")
        add_custom_target(release_${_TARGET_}_${DIR}_dir
            COMMAND ${CMAKE_COMMAND} -E make_directory ${RELEASE_TARGET}/${DIR_}
            COMMAND rsync -a --exclude '.git' ${CMAKE_CURRENT_SOURCE_DIR}/${DIR_}/ ${RELEASE_TARGET}/${DIR_}/
            COMMENT "install ${CMAKE_CURRENT_SOURCE_DIR}/${DIR} to ${RELEASE_TARGET}/${DIR}."
        )
        add_dependencies(release_all release_${_TARGET_}_${DIR}_dir)
    endforeach()
    set(ARGV)
endfunction()

function(release_file)
    string(REPLACE "${ROOT_DIR}" "${CONFIG_RELEASE_DIR}" RELEASE_TARGET "${CMAKE_CURRENT_SOURCE_DIR}")
    string(REPLACE "${ROOT_DIR}" "" RELATIVELY_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    string(REPLACE "/" "_" _TARGET_ "${RELATIVELY_DIR}")

    foreach(FILE_ ${ARGV})
        string(REPLACE "/" "_" FILEs "${FILE_}")
        add_custom_target(release_${_TARGET_}_${FILEs}_file
            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/${FILE_} ${RELEASE_TARGET}/${FILE_}
            COMMENT "install ${RELEASE_TARGET}/${FILE_}"
        )
        add_dependencies(release_all release_${_TARGET_}_${FILEs}_file)
    endforeach()
    set(ARGV)

endfunction()
