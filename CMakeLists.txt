cmake_minimum_required(VERSION 3.20)

project(Cassava)

set(SOURCE_FILES
    src/main.cpp
)

set(HEADER_FILES
)

set(GLAD_PATH C:/Stuff/Dev/SharedLib/glad)
set(STB_IMAGE_PATH C:/Stuff/Dev/SharedLib/stb_image)
set(IMGUI_PATH C:/Stuff/Dev/SharedLib/imgui)

include_directories($ENV{VULKAN_SDK}/include)
include_directories(${GLAD_PATH}/include)
include_directories(${STB_IMAGE_PATH}/include)
include_directories(${IMGUI_PATH})

find_package(OpenGL REQUIRED)
find_library(SDL_LIBRARY NAMES SDL3 HINTS "$ENV{VULKAN_SDK}/lib" REQUIRED)
add_library(glad STATIC ${GLAD_PATH}/src/glad.c)
add_library(stb_image STATIC ${STB_IMAGE_PATH}/stb_image.cpp)
add_library(imgui STATIC
    ${IMGUI_PATH}/imgui.cpp
    ${IMGUI_PATH}/imgui_demo.cpp
    ${IMGUI_PATH}/imgui_draw.cpp
    ${IMGUI_PATH}/imgui_tables.cpp
    ${IMGUI_PATH}/imgui_widgets.cpp
    ${IMGUI_PATH}/backends/imgui_impl_sdl3.cpp
    ${IMGUI_PATH}/backends/imgui_impl_opengl3.cpp
)

add_executable(Cassava ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(Cassava PRIVATE ${SDL_LIBRARY})
target_link_libraries(Cassava PRIVATE OpenGL::GL)
target_link_libraries(Cassava PRIVATE glad)
target_link_libraries(Cassava PRIVATE stb_image)
target_link_libraries(Cassava PRIVATE imgui)

target_compile_features(Cassava PRIVATE cxx_std_20)
target_compile_options(Cassava PRIVATE /EHsc)
target_compile_definitions(Cassava PRIVATE _CRT_SECURE_NO_WARNINGS)
set_target_properties(Cassava PROPERTIES DEBUGGER_WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
