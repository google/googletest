# Note: CMake support is community-based. The maintainers do not use CMake
# internally.

cmake_minimum_required(VERSION 3.16)

project(googletest-distribution)

set(GOOGLETEST_VERSION "1.18.0")

# Disable compiler-specific C++ extensions on supported platforms.
if(NOT CYGWIN AND NOT MSYS AND NOT CMAKE_SYSTEM_NAME STREQUAL "QNX")
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()

enable_testing()

include(CMakeDependentOption)
include(GNUInstallDirs)

# Note that the googlemock target already builds googletest.
option(BUILD_GMOCK "Builds the googlemock subproject" ON)
option(INSTALL_GTEST "Enable installation of googletest. (Projects embedding googletest may want to turn this OFF.)" ON)
option(GTEST_HAS_ABSL "Use Abseil and RE2. Requires Abseil and RE2 to be separately added to the build." OFF)

# Configure optional Abseil and RE2 dependencies.
if(GTEST_HAS_ABSL)
  if(NOT TARGET absl::base)
    find_package(absl REQUIRED)
  endif()

  if(NOT TARGET re2::re2)
    find_package(re2 REQUIRED)
  endif()

  # Validate that all required dependency targets are available.
  foreach(dep IN ITEMS absl::base re2::re2)
    if(NOT TARGET ${dep})
      message(FATAL_ERROR
        "GTEST_HAS_ABSL is ON, but target ${dep} is missing.")
    endif()
  endforeach()
endif()

# Google Mock also builds GoogleTest.
if(BUILD_GMOCK)
  add_subdirectory(googlemock)
else()
  add_subdirectory(googletest)
endif()
