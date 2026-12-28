if(DEFINED ENV{UNA_APP_KIT} AND NOT "$ENV{UNA_APP_KIT}" STREQUAL "")
    file(TO_CMAKE_PATH "$ENV{UNA_APP_KIT}" _UNA_APP_KIT_DIR)
else()
    get_filename_component(_UNA_APP_KIT_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../../una-app-kit" ABSOLUTE)
endif()

if(NOT EXISTS "${_UNA_APP_KIT_DIR}/cmake/una-kit.cmake")
    message(FATAL_ERROR "una-app-kit not found at ${_UNA_APP_KIT_DIR}. Set UNA_APP_KIT or place una-app-kit beside blaze-sundial.")
endif()

include("${_UNA_APP_KIT_DIR}/cmake/una-kit.cmake")

file(GLOB_RECURSE GUI_APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/gui/src/*.cpp"
)

set(GUI_APP_INCLUDE_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/gui/include"
)

una_kit_append_gui_assets(GUI_APP_SOURCES GUI_APP_INCLUDE_DIRS)
