cmake_path(GET CMAKE_CURRENT_LIST_FILE PARENT_PATH THIS_FILE_DIR)

include(${THIS_FILE_DIR}/basic_func.cmake)

create_project_linkfile(scripts/autolink)
