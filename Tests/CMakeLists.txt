cmake_minimum_required(VERSION 3.21)
project(BlazeSundialHostTests LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

if(NOT DEFINED ENV{UNA_SDK} OR "$ENV{UNA_SDK}" STREQUAL "")
    message(FATAL_ERROR "UNA_SDK environment variable is not set.")
endif()
file(TO_CMAKE_PATH "$ENV{UNA_SDK}" UNA_SDK_ROOT)

find_package(GTest CONFIG QUIET)
if(NOT GTest_FOUND)
    include("${UNA_SDK_ROOT}/Tests/Host/cmake/FetchGoogleTest.cmake")
endif()

set(COREJSON_DIR "${UNA_SDK_ROOT}/ThirdParty/coreJSON/source")
add_library(sundial_corejson STATIC
    "${COREJSON_DIR}/core_json.c"
)
target_include_directories(sundial_corejson PUBLIC
    "${COREJSON_DIR}/include"
)

add_library(sundial_sdk_host STATIC
    "${UNA_SDK_ROOT}/Tests/Host/support/KernelTestDoubles.cpp"
    "${UNA_SDK_ROOT}/Libs/Source/AppConfig/AppConfig.cpp"
    "${UNA_SDK_ROOT}/Libs/Source/JSON/JsonStreamReader.cpp"
    "${UNA_SDK_ROOT}/Libs/Source/Timer/Timer.cpp"
    "${UNA_SDK_ROOT}/Libs/Source/SensorLayer/SensorConnection.cpp"
    "${UNA_SDK_ROOT}/Libs/Source/UnaLogger/Logger.cpp"
    "${UNA_SDK_ROOT}/Libs/Source/Wrappers/StdLibWrappers.c"
)
target_include_directories(sundial_sdk_host PUBLIC
    "${UNA_SDK_ROOT}/Libs/Header"
    "${UNA_SDK_ROOT}/Tests/Host/support"
)
target_link_libraries(sundial_sdk_host PUBLIC sundial_corejson)

include("${CMAKE_CURRENT_LIST_DIR}/../Software/Libs/libs.cmake")

add_library(sundial_libs STATIC
    ${LIBS_SOURCES}
)
add_dependencies(sundial_libs sundial_icon_header)
target_include_directories(sundial_libs PUBLIC ${LIBS_INCLUDE_DIRS})
target_compile_definitions(sundial_libs PUBLIC
    APP_NAME="Blaze Sundial"
    APP_ID="496A28ADB1C8A978"
    DEV_ID="BLAZE"
    BUILD_VERSION="0.1.0-test"
)
target_link_libraries(sundial_libs PUBLIC sundial_sdk_host)

add_executable(sundial-host-tests test_face_config.cpp)
add_dependencies(sundial-host-tests sundial_icon_header)
target_compile_options(sundial_libs PRIVATE -Wall -Wextra -Wpedantic -Wno-gnu-zero-variadic-macro-arguments)
target_compile_options(sundial-host-tests PRIVATE -Wall -Wextra -Wpedantic -Wno-gnu-zero-variadic-macro-arguments)

find_package(Threads REQUIRED)
target_link_libraries(sundial-host-tests PRIVATE
    sundial_libs
    GTest::gtest_main
    Threads::Threads
)

include(CTest)
include(GoogleTest)
gtest_discover_tests(sundial-host-tests)
