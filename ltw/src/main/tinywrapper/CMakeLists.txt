cmake_minimum_required(VERSION 3.10.0)
project(LTW VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)

if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(CheckIPOSupported)
check_ipo_supported(RESULT ltw_ipo_supported OUTPUT ltw_ipo_error)
if(ltw_ipo_supported)
	set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
else()
	message(WARNING "LTO not supported: ${ltw_ipo_error}")
endif()

if(ANDROID AND ANDROID_ABI STREQUAL "armeabi-v7a")
	add_compile_options(-mfpu=neon)
endif()

find_package(Git QUIET)

add_library(ltw SHARED basevertex.c blending.c config.c egl.c framebuffer.c env.c glformats.c license_notice.c ltwlog.c main.c multidraw.c of_buffer_copier.c proc.c query.c shader_wrapper.c stats.c streamring.c string_utils.c stubs.c telemetry.c telemetry_writer.c texcache.c unpack.c vertexattrib.c)
include_directories("${CMAKE_SOURCE_DIR}")
add_subdirectory(unordered_map)
add_subdirectory(vgpu_shaderconv)
add_subdirectory(glsl_optimizer)

target_link_options(ltw PUBLIC  -Wl,--version-script=${CMAKE_SOURCE_DIR}/version.script -ffunction-sections -fdata-sections -Wl,--gc-sections)

string(TIMESTAMP BUILD_DATE "%d.%m.%y")
target_compile_definitions(ltw PRIVATE BUILD_DATE="${BUILD_DATE}")

if(GIT_FOUND)
	execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_HASH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --abbrev-ref HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_BRANCH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    # you kinda want to ensure the branch name is really empty as CMake can return false for some branch names
    if(GIT_HASH AND NOT GIT_BRANCH STREQUAL "")
    	target_compile_definitions(ltw PRIVATE GIT_HASH="${GIT_HASH}" GIT_BRANCH="${GIT_BRANCH}")
	endif()
endif()

target_link_libraries(ltw unordered_map vgpu_shaderconv glsl_optimizer)
if(ANDROID)
	target_link_libraries(ltw log)
endif()

