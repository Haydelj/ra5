cmake_minimum_required(VERSION 3.16.0 FATAL_ERROR)

project(ra5 CXX)

################################################################################
# Detect target architecture
################################################################################

if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64|ARM64")
    set(TARGET_ARCH "arm64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|amd64")
    set(TARGET_ARCH "x64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "i[3-6]86|x86")
    set(TARGET_ARCH "x86")
else()
    set(TARGET_ARCH "${CMAKE_SYSTEM_PROCESSOR}")
endif()

message(STATUS "Target architecture: ${TARGET_ARCH}")
message(STATUS "Host system:         ${CMAKE_SYSTEM_NAME}")

################################################################################
# Arch flags (Clang / GCC / AppleClang)
################################################################################

if(APPLE)
    if("${TARGET_ARCH}" STREQUAL "arm64")
        add_compile_options(-arch arm64)
        add_link_options(-arch arm64)
    elseif("${TARGET_ARCH}" STREQUAL "x64")
        add_compile_options(-arch x86_64)
        add_link_options(-arch x86_64)
    endif()
else()
    # Linux — only x86 needs an explicit flag; x64 and arm64 are native
    if("${TARGET_ARCH}" STREQUAL "x86")
        add_compile_options(-m32)
        add_link_options(-m32)
    endif()
endif()

if(APPLE AND MACOS_UNIVERSAL)
    message(STATUS "Building macOS Universal Binary (arm64 + x86_64)")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()

################################################################################
# Build type flags
################################################################################

set(CMAKE_CONFIGURATION_TYPES "Debug" "Release" CACHE STRING "" FORCE)
set(CMAKE_CXX_FLAGS_DEBUG   "-g -O0 -DDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")

#set(CMAKE_BUILD_TYPE Debug)
#set(CMAKE_CXX_FLAGS_DEBUG "-g3 -O0 -DDEBUG")  # -g3 includes macro info too


include(CMake/Utils.cmake)
include(CMake/GlobalSettingsInclude.cmake OPTIONAL)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

set(LIBRAW_PATH "${CMAKE_SOURCE_DIR}/include/LibRaw")

add_subdirectory(include/LibRaw-cmake)
add_subdirectory(ra5)

