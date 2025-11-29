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

# 소스 파일
set(SOURCES
        src/main.cpp
        src/glad.c
        src/MazeGame.cpp   
        src/Board.cpp          
        src/Sphere.cpp  
)

set(HEADERS
        include/glad/glad.h
        include/MazeGame.h   
        include/Board.h        
        include/Sphere.h      
        include/Vec3.h         
)

# 실행 파일 생성
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Include 경로
target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${OPENGL_INCLUDE_DIR}
        ${glm_SOURCE_DIR}
)

# 라이브러리 링크
target_link_libraries(${PROJECT_NAME} PRIVATE
        glfw
        ${OPENGL_LIBRARIES}
)

# 플랫폼/컴파일러별 설정
if(WIN32)
    # Windows 전용
    target_link_libraries(${PROJECT_NAME} PRIVATE opengl32)

    if(MINGW)
        # MinGW 전용 설정
        target_link_libraries(${PROJECT_NAME} PRIVATE
                gdi32    # GDI32 (Windows Graphics)
                winmm    # Windows Multimedia
        )
        # 정적 링크 (선택사항)
        # target_link_options(${PROJECT_NAME} PRIVATE -static-libgcc -static-libstdc++)
        message(STATUS "✅ Configured for Windows (MinGW/GCC)")
    elseif(MSVC)
        # MSVC 전용 설정
        target_compile_options(${PROJECT_NAME} PRIVATE /W4)
        message(STATUS "✅ Configured for Windows (MSVC)")
    endif()

elseif(APPLE)
    # macOS 전용
    target_link_libraries(${PROJECT_NAME} PRIVATE
            "-framework Cocoa"
            "-framework IOKit"
            "-framework CoreVideo"
            "-framework OpenGL"
    )
    target_compile_definitions(${PROJECT_NAME} PRIVATE GL_SILENCE_DEPRECATION)
    message(STATUS "✅ Configured for macOS")

elseif(UNIX AND NOT APPLE)
    # Linux 전용
    target_link_libraries(${PROJECT_NAME} PRIVATE
            ${CMAKE_DL_LIBS}
            pthread
            X11
    )
    message(STATUS "✅ Configured for Linux")
endif()

# Shader 파일 복사
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
)

message(STATUS "Configuration complete!")
