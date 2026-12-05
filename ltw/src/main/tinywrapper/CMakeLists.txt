cmake_minimum_required(VERSION 3.10.0)
project(LTW VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(Git QUIET)

add_library(ltw SHARED basevertex.c blending.c egl.c framebuffer.c env.c glformats.c license_notice.c main.c multidraw.c of_buffer_copier.c proc.c query.c shader_wrapper.c string_utils.c stubs.c unpack.c vertexattrib.c)
include_directories("${CMAKE_SOURCE_DIR}" "EGL" "GLES3" "GL" "KHR")
add_subdirectory(unordered_map)
add_subdirectory(vgpu_shaderconv)
add_subdirectory(glsl_optimizer)

if(APPLE)
	target_link_options(ltw PUBLIC -ffunction-sections -fdata-sections -flto -Wl,-exported_symbols_list,${CMAKE_SOURCE_DIR}/exported_symbols.txt)
else() 
	target_link_options(ltw PUBLIC  -Wl,--version-script=${CMAKE_SOURCE_DIR}/version.script -ffunction-sections -fdata-sections -flto -Wl,--gc-sections)
endif()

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

