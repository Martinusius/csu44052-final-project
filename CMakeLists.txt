cmake_minimum_required(VERSION 3.16)
project(tracing_world C CXX)

find_package(OpenGL REQUIRED)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

add_subdirectory(external)

add_executable(tracing_world
	src/main.cpp
	src/third_party.cpp
	src/render/shader.cpp
)

target_include_directories(tracing_world PRIVATE
	external/glfw-3.1.2/include/
	external/glm-0.9.7.1/
	external/tinygltf-2.9.3/
	src/
)

target_link_libraries(tracing_world
	${OPENGL_LIBRARY}
	glfw
	glad
)

target_precompile_headers(tracing_world PRIVATE
	<glad/gl.h>
	<GLFW/glfw3.h>
	<glm/glm.hpp>
	<glm/gtc/matrix_transform.hpp>
	<glm/gtc/type_ptr.hpp>
	<tiny_gltf.h>
	<vector>
	<map>
	<string>
	<iostream>
	<sstream>
)
set_source_files_properties(src/third_party.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

target_compile_definitions(tracing_world PRIVATE
	PROJECT_DIR="${CMAKE_SOURCE_DIR}"
	_CRT_SECURE_NO_WARNINGS
)

if(MSVC)
	target_compile_options(tracing_world PRIVATE /utf-8 /W3 /wd4244 /wd4267)
	set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT tracing_world)
endif()
