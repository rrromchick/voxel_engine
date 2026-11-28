cmake_minimum_required(VERSION 3.16)
project(voxel_engine CXX C)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose the type of build." FORCE)
endif()

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

find_package(OpenGL REQUIRED)
add_subdirectory(external/glfw)
add_subdirectory(external/glm)

add_library(glad external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

add_library(imgui STATIC
    external/imgui/imgui.cpp
    external/imgui/imgui_draw.cpp
    external/imgui/imgui_tables.cpp
    external/imgui/imgui_widgets.cpp
    external/imgui/backends/imgui_impl_glfw.cpp
    external/imgui/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
    external/imgui
    external/imgui/backends
)
target_link_libraries(imgui PUBLIC glfw glad OpenGL::GL)

add_library(sqlite3 STATIC external/sqlite3.c external/sqlite3.h)
target_include_directories(sqlite3 PUBLIC external)
target_compile_options(sqlite3 PRIVATE -w)

add_library(engine_core STATIC
    src/gfx/Texture.cpp
    src/gfx/Mesh.cpp
    src/gfx/VoxelRenderer.cpp
    src/gfx/LineBatch.cpp
    src/voxels/Chunk.cpp
    src/voxels/WorldGenerator.cpp
    src/voxels/Level.cpp
    src/lighting/Lightmap.cpp
    src/lighting/LightSolver.cpp
    src/lighting/Lighting.cpp
    src/files/WorldFiles.cpp
    src/physics/PhysicsSolver.cpp
    src/state/StateGame.cpp 
    src/state/StateMainMenu.cpp
    src/Player.cpp
    src/gfx/VoxelModel.cpp
    src/util/Animator.hpp
    src/util/Database.cpp
    src/util/ThreadPool.hpp
)

target_include_directories(engine_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx
    ${CMAKE_CURRENT_SOURCE_DIR}/src/lighting
    ${CMAKE_CURRENT_SOURCE_DIR}/src/util
    ${CMAKE_CURRENT_SOURCE_DIR}/src/voxels
    ${CMAKE_CURRENT_SOURCE_DIR}/src/window
    ${CMAKE_CURRENT_SOURCE_DIR}/src/files
    ${CMAKE_CURRENT_SOURCE_DIR}/src/physics
    ${CMAKE_CURRENT_SOURCE_DIR}/src/state
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network
    external
    external/glm/glm
)

target_link_libraries(engine_core PUBLIC
    glfw
    glad
    glm::glm
    OpenGL::GL
    imgui
    sqlite3
    $<$<PLATFORM_ID:Windows>:ws2_32>
)

include(FetchContent)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) 
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(voxel_tests
    tests/test_lightmap.cpp
    tests/test_lighting.cpp
    tests/test_physics.cpp
)

target_link_libraries(voxel_tests PRIVATE
    engine_core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(voxel_tests)

if(MSVC)
    target_compile_options(engine_core PRIVATE /Zc:__cplusplus /permissive- /Zi /Oy-)
    add_link_options(/DEBUG)
else()
    add_compile_options(
        -gdwarf-4
        -fno-omit-frame-pointer
        -funwind-tables
    )
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_link_options(-Wl,--allow-multiple-definition -static)
endif()

add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE engine_core)

add_executable(client src/client.cpp)
target_link_libraries(client PRIVATE engine_core)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/res"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/res"
)
