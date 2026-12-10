cmake_minimum_required(VERSION 3.24)

project(galsim
  VERSION 0.1.0
  DESCRIPTION "Engine-independent simulation core for the prehistoric Galicia game"
  LANGUAGES C CXX)  # C: only to prove that the public C interface is plain C.

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(GALSIM_BUILD_TESTS "Build the automated test suite" ON)
option(GALSIM_BUILD_CLI "Build the headless command-line runner" ON)
option(GALSIM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(GALSIM_SANITIZE "Build with AddressSanitizer + UBSan (GCC/Clang only)" OFF)

if(GALSIM_BUILD_TESTS)
  enable_testing()
endif()

add_subdirectory(sim)
