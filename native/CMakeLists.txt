cmake_minimum_required(VERSION 3.24)
project(GeoFlow LANGUAGES CXX)
find_package(SDL3 CONFIG REQUIRED)
set(IMGUI_DIR "" CACHE PATH "Dear ImGui source directory")
add_executable(GeoFlow main.cpp
    ${IMGUI_DIR}/imgui.cpp ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_draw.cpp ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdlgpu3.cpp)
target_compile_features(GeoFlow PRIVATE cxx_std_20)
target_include_directories(GeoFlow PRIVATE ${IMGUI_DIR})
target_link_libraries(GeoFlow PRIVATE SDL3::SDL3)
if(MSVC)
    target_compile_options(GeoFlow PRIVATE /utf-8)
endif()
foreach(shader terrain.vert.spv terrain.frag.spv)
    add_custom_command(TARGET GeoFlow POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/${shader} $<TARGET_FILE_DIR:GeoFlow>)
endforeach()
