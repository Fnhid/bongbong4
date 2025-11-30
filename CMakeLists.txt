cmake_minimum_required(VERSION 3.15)
project(Bongbong4)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 플랫폼 및 컴파일러 감지
if(WIN32)
    if(MINGW)
        message(STATUS "Detected MinGW/GCC on Windows")
        set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
    elseif(MSVC)
        message(STATUS "Detected MSVC on Windows")
    endif()
endif()

# 플랫폼별 경로 설정
if(APPLE)
    if(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "arm64")
        list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")
    else()
        list(APPEND CMAKE_PREFIX_PATH "/usr/local")
    endif()
endif()

include(FetchContent)

message(STATUS "Configuring for ${CMAKE_SYSTEM_NAME}...")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Fetching dependencies (GLFW, GLM)...")

# GLFW 3.3.8
FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.3.8
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# GLM 1.0.1
FetchContent_Declare(
        glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 1.0.1
)
FetchContent_MakeAvailable(glm)

# OpenGL
find_package(OpenGL REQUIRED)
if(NOT OPENGL_FOUND)
    message(FATAL_ERROR "OpenGL not found!")
endif()

# ==================== SERVER 프로그램 ====================
message(STATUS "📦 Building Server...")

set(SERVER_SOURCES
        src/Server_main.cpp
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

target_include_directories(Bongbong4Server PRIVATE
        ${CMAKE_SOURCE_DIR}/include
)

# Server 링크 (네트워킹 라이브러리 필요시 추가)
if(APPLE)
    target_link_libraries(Bongbong4Server PRIVATE
            "-framework Cocoa"
            "-framework Foundation"
    )
    message(STATUS "✅ Server configured for macOS")
elseif(UNIX AND NOT APPLE)
    target_link_libraries(Bongbong4Server PRIVATE pthread)
    message(STATUS "✅ Server configured for Linux")
elseif(WIN32)
    target_link_libraries(Bongbong4Server PRIVATE ws2_32)
    message(STATUS "✅ Server configured for Windows")
endif()

# ==================== CLIENT 프로그램 ====================
message(STATUS "📦 Building Client (OpenGL)...")

set(CLIENT_SOURCES
        src/Client_main.cpp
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

# Include 경로
target_include_directories(Bongbong4Client PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${OPENGL_INCLUDE_DIR}
        ${glm_SOURCE_DIR}
)

# 라이브러리 링크
target_link_libraries(Bongbong4Client PRIVATE
        glfw
        ${OPENGL_LIBRARIES}
)

# 플랫폼/컴파일러별 설정
if(WIN32)
    target_link_libraries(Bongbong4Client PRIVATE opengl32)
    if(MINGW)
        target_link_libraries(Bongbong4Client PRIVATE gdi32 winmm)
        message(STATUS "✅ Client configured for Windows (MinGW/GCC)")
    elseif(MSVC)
        target_compile_options(Bongbong4Client PRIVATE /W4)
        message(STATUS "✅ Client configured for Windows (MSVC)")
    endif()
elseif(APPLE)
    target_link_libraries(Bongbong4Client PRIVATE
            "-framework Cocoa"
            "-framework IOKit"
            "-framework CoreVideo"
            "-framework OpenGL"
    )
    target_compile_definitions(Bongbong4Client PRIVATE GL_SILENCE_DEPRECATION)
    message(STATUS "✅ Client configured for macOS")
elseif(UNIX AND NOT APPLE)
    target_link_libraries(Bongbong4Client PRIVATE
            ${CMAKE_DL_LIBS}
            pthread
            X11
    )
    message(STATUS "✅ Client configured for Linux")
endif()

# Shader 파일 복사 (Client만)
add_custom_command(TARGET Bongbong4Client POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:Bongbong4Client>/shaders
)

message(STATUS "✅ Configuration complete!")
message(STATUS "")
message(STATUS "Build targets:")
message(STATUS "  - Bongbong4Server  (Server program)")
message(STATUS "  - Bongbong4Client  (OpenGL Client)")
