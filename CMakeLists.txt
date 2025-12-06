cmake_minimum_required(VERSION 3.15)
project(Bongbong4)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ============================
# Platform Check (Windows Only)
# ============================
if(NOT WIN32)
    message(FATAL_ERROR "❌ This project now supports only Windows build.")
else()
    message(STATUS "Detected Windows")
endif()

# ============================
# Dependencies (GLFW, GLM)
# ============================
include(FetchContent)

# GLFW
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.3.8
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
)
FetchContent_MakeAvailable(glm)

find_package(OpenGL REQUIRED)

# ============================
# SERVER
# ============================
message(STATUS "📦 Building Server")

set(SERVER_SOURCES
    src/Server_main.cpp       # 통합된 단일 entry point 파일
    src/Server.cpp
)

set(SERVER_HEADERS
    include/Server.h
    include/MazeTypes.h
    include/Direction.h
    include/Player.h
    include/Vec3.h
)

add_executable(Bongbong4Server ${SERVER_SOURCES} ${SERVER_HEADERS})

target_include_directories(Bongbong4Server PRIVATE ${CMAKE_SOURCE_DIR}/include)

target_link_libraries(Bongbong4Server PRIVATE ws2_32)

# ============================
# CLIENT
# ============================
message(STATUS "📦 Building Client")

set(CLIENT_SOURCES
    src/Client_main.cpp       # 통합된 단일 entry point 파일
    src/glad.c
    src/MazeGame.cpp
    src/Board.cpp
    src/Sphere.cpp
)

set(CLIENT_HEADERS
    include/glad/glad.h
    include/MazeGame.h
    include/Board.h
    include/Sphere.h
    include/Vec3.h
)

add_executable(Bongbong4Client ${CLIENT_SOURCES} ${CLIENT_HEADERS})

target_include_directories(Bongbong4Client PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${OPENGL_INCLUDE_DIR}
    ${glm_SOURCE_DIR}
)

target_link_libraries(Bongbong4Client PRIVATE
    glfw
    ${OPENGL_LIBRARIES}
    ws2_32
    opengl32
    gdi32
    winmm
)

# ============================
# Shader Copy
# ============================
add_custom_command(TARGET Bongbong4Client POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/shaders
    $<TARGET_FILE_DIR:Bongbong4Client>/shaders
)

message(STATUS "🎉 Build Configuration Complete")
message(STATUS "Targets built:")
message(STATUS "  - Bongbong4Server")
message(STATUS "  - Bongbong4Client")
