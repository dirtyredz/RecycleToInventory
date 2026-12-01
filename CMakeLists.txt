cmake_minimum_required(VERSION 3.20)
project(RecycleNative CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")  # static CRT (/MT)

include(FetchContent)
FetchContent_Declare(minhook
    GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git
    GIT_TAG v1.3.4)
set(MINHOOK_BUILD_SHARED_LIB OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(minhook)

# Installed in the game as Win64\version.dll (see src/VersionProxy.cpp).
add_library(RecycleNative SHARED
    src/DllMain.cpp
    src/VersionProxy.cpp
    src/Pattern.cpp
    src/Scan.cpp
    src/Hooks.cpp)
target_include_directories(RecycleNative PRIVATE src)
target_compile_definitions(RecycleNative PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(RecycleNative PRIVATE /W4 /Zi)
target_link_options(RecycleNative PRIVATE /DEBUG /OPT:REF /OPT:ICF)
target_link_libraries(RecycleNative PRIVATE minhook)

# Offline check: every signature unique at its expected RVA in an exe file.
add_executable(aobcheck tools/aobcheck.cpp src/Pattern.cpp)
target_include_directories(aobcheck PRIVATE src)
target_compile_definitions(aobcheck PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(aobcheck PRIVATE /W4)
