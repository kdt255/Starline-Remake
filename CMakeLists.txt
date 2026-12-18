cmake_minimum_required(VERSION 3.21)
project(Starline-Remake LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE starline_sources CONFIGURE_DEPENDS src/*.cpp src/*.hpp)

add_library(imgui STATIC
	external/imgui/imgui.cpp
	external/imgui/imgui_draw.cpp
	external/imgui/imgui_tables.cpp
	external/imgui/imgui_widgets.cpp
	external/imgui/backends/imgui_impl_dx11.cpp
	external/imgui/backends/imgui_impl_win32.cpp)
target_include_directories(imgui PUBLIC external/imgui)

add_executable(Starline-Remake WIN32 ${starline_sources} src/app/version.rc)
target_include_directories(Starline-Remake PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(Starline-Remake PRIVATE UNICODE _UNICODE)
target_compile_options(Starline-Remake PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(Starline-Remake PRIVATE imgui d3d11 dxgi dcomp windowscodecs ole32)

add_custom_command(TARGET Starline-Remake POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${CMAKE_CURRENT_SOURCE_DIR}/external/fonts $<TARGET_FILE_DIR:Starline-Remake>/fonts)
