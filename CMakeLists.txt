cmake_minimum_required(VERSION 3.15...3.27)

set(CMAKE_CXX_STANDARD 17 CACHE STRING "The C++ standard to use")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS "/utf-8")
set(CMAKE_C_FLAGS "/utf-8")
add_compile_definitions(_SILENCE_ALL_CXX17_DEPRECATION_WARNINGS)

project(FNE VERSION 1.0 DESCRIPTION "exe that computes and displays the value of its filename expression" LANGUAGES CXX)

# TARGET
set(FNE_SOURCE_FILES
    "src/main.cpp"
)
if (WIN32)
  add_executable(FNE WIN32 ${FNE_SOURCE_FILES})
else()
  add_executable(FNE ${FNE_SOURCE_FILES})
endif()
target_include_directories(FNE PUBLIC "src")

# DEPENDENCIES
find_package(Eigen3 CONFIG REQUIRED)
target_link_libraries(FNE PUBLIC Eigen3::Eigen)

set(RAYLIB_VERSION 5.0)
find_package(raylib ${RAYLIB_VERSION} QUIET) # QUIET or REQUIRED
if (NOT raylib_FOUND) # If there's none, fetch and build raylib
  include(FetchContent)
  FetchContent_Declare(
    raylib
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
    URL https://github.com/raysan5/raylib/archive/refs/tags/${RAYLIB_VERSION}.tar.gz
  )
  FetchContent_GetProperties(raylib)
  if (NOT raylib_POPULATED) # Have we downloaded raylib yet?
    set(FETCHCONTENT_QUIET NO)
    FetchContent_Populate(raylib)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE) # don't build the supplied examples
    add_subdirectory(${raylib_SOURCE_DIR} ${raylib_BINARY_DIR})
  endif()
endif()

if (WIN32)
    set(SUBSYSTEM_LINKER_OPTIONS "/ENTRY:mainCRTStartup")
else()
    set(SUBSYSTEM_LINKER_OPTIONS "-mwindows")
endif()

target_link_options(FNE PRIVATE ${SUBSYSTEM_LINKER_OPTIONS})
target_link_libraries(FNE PUBLIC raylib)