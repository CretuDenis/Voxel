cmake_minimum_required(VERSION 3.10)
project(TestCraft)

set(CMAKE_CXX_STANDARD 17)

include_directories(${PROJECT_SOURCE_DIR}/include)

add_subdirectory(extern/GLFW)
include_directories(extern/GLFW/include)

add_library(glad extern/glad/src/glad.c)
target_include_directories(glad PUBLIC extern/glad/include)

include_directories(extern/glm)

file(GLOB_RECURSE SOURCES src/*.cpp)
add_executable(TestCraft ${SOURCES})

target_link_libraries(TestCraft PRIVATE glfw glad)


if(UNIX)
    find_package(OpenGL REQUIRED)
    target_link_libraries(TestCraft PRIVATE OpenGL::GL)
endif()
