if(DEFINED ENV{UNA_SDK} AND NOT "$ENV{UNA_SDK}" STREQUAL "")
    file(TO_CMAKE_PATH "$ENV{UNA_SDK}" _SUNDIAL_SDK_ROOT)
else()
    message(FATAL_ERROR "UNA_SDK environment variable is not set. Point it at the UNA SDK root.")
endif()

if(DEFINED UNA_PYTHON_EXECUTABLE AND UNA_PYTHON_EXECUTABLE)
    set(_SUNDIAL_PYTHON "${UNA_PYTHON_EXECUTABLE}")
else()
    find_program(_SUNDIAL_PYTHON NAMES python3 python REQUIRED)
endif()

set(_SUNDIAL_ICON_PNG "${CMAKE_CURRENT_LIST_DIR}/../../Resources/icon_60x60.png")
set(_SUNDIAL_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(_SUNDIAL_ICON_HEADER "${_SUNDIAL_GEN_DIR}/IconBlazeSundial.h")
set(_SUNDIAL_PNG2ABGR "${_SUNDIAL_SDK_ROOT}/Utilities/Scripts/png2abgr2222/png2abgr2222.py")

if(NOT TARGET sundial_icon_header)
    add_custom_command(
        OUTPUT "${_SUNDIAL_ICON_HEADER}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_SUNDIAL_GEN_DIR}"
        COMMAND "${_SUNDIAL_PYTHON}" "${_SUNDIAL_PNG2ABGR}"
                --inputs "${_SUNDIAL_ICON_PNG}"
                -o "${_SUNDIAL_ICON_HEADER}"
                --name ICON_60X60
        DEPENDS "${_SUNDIAL_ICON_PNG}" "${_SUNDIAL_PNG2ABGR}"
        COMMENT "Generating IconBlazeSundial.h from Resources/icon_60x60.png"
        VERBATIM
    )
    add_custom_target(sundial_icon_header DEPENDS "${_SUNDIAL_ICON_HEADER}")
endif()

set_source_files_properties("${_SUNDIAL_ICON_HEADER}" PROPERTIES
    GENERATED TRUE
    HEADER_FILE_ONLY TRUE
)

file(GLOB_RECURSE LIBS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/Sources/*.c"
    "${CMAKE_CURRENT_LIST_DIR}/Sources/*.cpp"
)
list(APPEND LIBS_SOURCES "${_SUNDIAL_ICON_HEADER}")

set(LIBS_INCLUDE_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/Header"
    "${_SUNDIAL_GEN_DIR}"
)
