주의: 윈도우 빌드가 테스트되지 않았습니다
한번 돌려보시고 안되면 연락주세요

## System Requirements
- CMake 3.15+
- C++17 compatible compiler
- OpenGL 3.3+ compatible GPU


## Setup Instructions

### Windows (Option 1: Visual Studio 2019/2022)

1. Install Visual Studio with C++ support
2. Install CMake: https://cmake.org/download/
3. Clone repository
4. Generate Visual Studio project:
5. Open `TeamOpenGLProject.sln` and build; run scripts below
```shell
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
```

### Windows (Option 2: MinGW/GCC)

**Recommended for students familiar with GCC or cross-platform development**

#### 1. Install MinGW-w64

**Option A: MSYS2 (권장)**
1. Download MSYS2: https://www.msys2.org/
2. Install and open MSYS2 terminal
3. Update packages: `pacman -Syu`
4. install dev tools: `pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-make`
5. Add to PATH: `C:\msys64\mingw64\bin`

**Option B: WinLibs (간편 설치)**
1. Download from: https://winlibs.com/
2. Extract to `C:\mingw64\`
3. Add to PATH: `C:\mingw64\bin`

#### 2. Install CMake
- Download from: https://cmake.org/download/
- During installation, select "Add CMake to system PATH"

#### 3. Verify Installation
```shell
gcc --version # Should show GCC version
cmake --version # Should show CMake version
```

#### 4. Build Project
``` shell
git clone <repository-url>
cd team_opengl_project
mkdir build && cd build
cmake .. -G "MinGW Makefiles"
cmake --build . --parallel 4
./Bongbong4.exe
```

