cmake_minimum_required(VERSION 3.24)

project(ModusUi VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(CMakeDependentOption)

option(MODUSUI_BUILD_EXAMPLES "Build example apps" ON)
option(MODUSUI_BUILD_TESTS "Build unit tests" ON)
set(MODUSUI_BACKEND "auto" CACHE STRING "Render backend: auto, vulkan, metal")
set_property(CACHE MODUSUI_BACKEND PROPERTY STRINGS auto vulkan metal gl)

if(MODUSUI_BACKEND STREQUAL "auto")
  if(APPLE)
    set(MODUSUI_BACKEND metal)
  else()
    set(MODUSUI_BACKEND vulkan)
  endif()
endif()

string(TOLOWER "${MODUSUI_BACKEND}" MODUSUI_BACKEND)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(Dependencies)
include(Warnings)

add_subdirectory(ModusUi)

if(MODUSUI_BUILD_TESTS)
  enable_testing()
  add_subdirectory(Tests)
endif()
