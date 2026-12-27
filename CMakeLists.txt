#
cmake_minimum_required(VERSION 3.5)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Do not build in-source. Please remove CMakeCache.txt and the CMakeFiles/ directory. Then build out-of-source.")
endif()

project(tinyvulkan VERSION 1.0.0 LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "This project requires Windows and MSVC.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "This project requires a 64-bit target.")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(tinyvulkan WIN32 src/main.cpp)
target_include_directories(tinyvulkan PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
find_package(Vulkan REQUIRED)
target_include_directories(tinyvulkan PUBLIC ${Vulkan_INCLUDE_DIRS})
target_link_libraries(tinyvulkan PRIVATE Vulkan::Vulkan)
target_link_libraries(tinyvulkan PRIVATE kernel32.lib user32.lib)

set_target_properties(tinyvulkan PROPERTIES
    CXX_EXTENSIONS OFF
    DEBUG_POSTFIX d
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_SOURCE_DIR}/bin"
)

target_compile_definitions(tinyvulkan PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_compile_options(tinyvulkan PRIVATE
    /nologo
    /Zc:__cplusplus /Zc:alignedNew /Zc:checkGwOdr /Zc:enumTypes
    /utf-8
    /EHsc
    /fp:precise
    /diagnostics:caret
    /Zc:preprocessor
    /permissive-
    /std:c++latest
    /Wall
    /wd5039
)

target_link_options(tinyvulkan PRIVATE /entry:maincrt /MANIFEST:NO)

set_target_properties(tinyvulkan PROPERTIES OUTPUT_NAME "tinyvulkan64")

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    string(REPLACE "/O2" "/O1" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
    target_compile_definitions(tinyvulkan PRIVATE NDEBUG)
    target_compile_options(tinyvulkan PRIVATE /GS- /GF /MP /volatileMetadata- /d2VolatileMetadata-)
    target_link_options(tinyvulkan PRIVATE
        /MERGE:.pdata=.text /MERGE:.rdata=.text
        /ALIGN:16 /INCREMENTAL:NO /RELEASE /DEBUG:NONE
        /emittoolversioninfo:no /emitpogophaseinfo /emitvolatilemetadata:no
    )
    if(NOT EXISTS "${CMAKE_SOURCE_DIR}/stub.bin")
        file(WRITE "${CMAKE_SOURCE_DIR}/newstub.txt" "4D 5A 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 40 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00")
        execute_process(
            COMMAND certutil -f -decodehex newstub.txt stub.bin
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        )
        file(REMOVE "${CMAKE_SOURCE_DIR}/newstub.txt")
    endif()

    if(EXISTS "${CMAKE_SOURCE_DIR}/stub.bin")
        target_link_options(tinyvulkan PRIVATE "/stub:${CMAKE_SOURCE_DIR}/stub.bin")
    else()
        message(WARNING "Could not find stub.bin")
    endif()

endif()

set(shader_header "${CMAKE_CURRENT_SOURCE_DIR}/src/triangle_shaders.h")
add_custom_command(
    OUTPUT "${shader_header}"
    COMMAND cmd /c "${CMAKE_CURRENT_SOURCE_DIR}/generate_shaders.cmd"
    DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/generate_shaders.cmd"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/triangle.vert"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/triangle.frag"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VERBATIM
)
set_source_files_properties("${shader_header}" PROPERTIES GENERATED TRUE)
target_sources(tinyvulkan PRIVATE "${shader_header}")

