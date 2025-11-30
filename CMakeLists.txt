cmake_minimum_required(VERSION 3.15)
project(Bongbong4)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


# ============================
# Platform Detection
# ============================
if(WIN32)
    message(STATUS "Detected Windows")
elseif(APPLE)
    message(STATUS "Detected macOS")
else()
    message(FATAL_ERROR "❌ This project only supports Windows and macOS.")
endif()


# ============================
# Fetch Dependencies (GLFW, GLM)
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


# ==============================================================
#  SERVER  (OS-Specific: only main file changes)
# ==============================================================
message(STATUS "📦 Building Server")

if(WIN32)
    set(SERVER_MAIN src/Server_main_win.cpp)
elseif(APPLE)
    set(SERVER_MAIN src/Server_main_mac.cpp)
endif()

set(SERVER_SOURCES
    ${SERVER_MAIN}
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

if(WIN32)
    target_link_libraries(Bongbong4Server PRIVATE ws2_32)
elseif(APPLE)
    target_link_libraries(Bongbong4Server PRIVATE
        "-framework Cocoa"
        "-framework Foundation"
    )
endif()


# ==============================================================
#  CLIENT (OS-Specific: only main file changes)
# ==============================================================
message(STATUS "📦 Building Client")

if(WIN32)
    set(CLIENT_MAIN src/Client_main_win.cpp)
elseif(APPLE)
    set(CLIENT_MAIN src/Client_main_mac.cpp)
endif()

set(CLIENT_SOURCES
    ${CLIENT_MAIN}
    src/glad.c
    src/MazeGame.cpp
    src/Board.cpp
    src/Sphere.cpp     # Sphere는 공통 사용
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
)

if(WIN32)
    target_link_libraries(Bongbong4Client PRIVATE
        ws2_32
        opengl32
        gdi32
        winmm
    )
    message(STATUS "✅ Client configured for Windows")

elseif(APPLE)
    target_link_libraries(Bongbong4Client PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
        "-framework OpenGL"
    )
    message(STATUS "✅ Client configured for macOS")
endif()


# ==============================================================
# Shader Copy (Client-only)
# ==============================================================
add_custom_command(TARGET Bongbong4Client POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/shaders
    $<TARGET_FILE_DIR:Bongbong4Client>/shaders
)

message(STATUS "🎉 Build Configuration Complete")
message(STATUS "Targets built:")
message(STATUS "  - Bongbong4Server")
message(STATUS "  - Bongbong4Client")
