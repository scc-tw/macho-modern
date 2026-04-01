cmake_minimum_required(VERSION 3.20)

project(macho-modern VERSION 1.0.0 LANGUAGES C CXX)

# --- Options ---
option(MACHO_BUILD_TESTS    "Build macho-modern tests"              ON)
option(MACHO_BUILD_EXAMPLES "Build macho-modern examples"           ON)
option(MACHO_FETCH_GTEST    "Fetch Google Test via FetchContent"   OFF)

# --- C++ Standard ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Build Tools ---
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    message(STATUS "Setting build type to 'Release' as none was specified.")
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the type of build." FORCE)
endif()

# --- Compiler Warnings ---
set(MACHO_WARNINGS
    -Wall -Wextra -Wpedantic -Werror
    -Wshadow -Wconversion -Wsign-conversion
    -Wnon-virtual-dtor -Wold-style-cast -Wcast-align
    -Woverloaded-virtual -Wunused
    -Wnull-dereference -Wdouble-promotion
    -Wformat=2 -Wimplicit-fallthrough
)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    list(APPEND MACHO_WARNINGS -Wduplicated-cond -Wduplicated-branches -Wlogical-op)
endif()

# --- Library Target ---
add_library(macho-modern INTERFACE)
add_library(macho::macho-modern ALIAS macho-modern)

target_include_directories(
    macho-modern
    INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_options(macho-modern INTERFACE ${MACHO_WARNINGS})

# --- Dependencies (Google Test) ---
if(MACHO_BUILD_TESTS)
    find_package(GTest QUIET)

    if(NOT GTest_FOUND)
        if(MACHO_FETCH_GTEST)
            message(STATUS "GTest not found — fetching via FetchContent")
            include(FetchContent)
            FetchContent_Declare(
              googletest
              URL https://github.com/google/googletest/archive/refs/tags/v1.13.0.zip
            )
            set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
            FetchContent_MakeAvailable(googletest)
        else()
            message(WARNING
                "GTest not found and MACHO_FETCH_GTEST is OFF — "
                "tests disabled. Pass -DMACHO_FETCH_GTEST=ON to auto-download, "
                "or install GTest system-wide.")
            set(MACHO_BUILD_TESTS OFF)
        endif()
    endif()

    if(MACHO_BUILD_TESTS)
        enable_testing()
        add_subdirectory(tests)
    endif()
endif()

if(MACHO_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# --- Install ---
include(GNUInstallDirs)
install(TARGETS macho-modern EXPORT macho-modern-targets)
install(DIRECTORY include/macho DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT macho-modern-targets
    FILE macho-modern-config.cmake
    NAMESPACE macho::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/macho-modern)
