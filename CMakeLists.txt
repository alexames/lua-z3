cmake_minimum_required(VERSION 3.21)

set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")

# Lua version selection (5.1, 5.2, 5.3, 5.4, 5.5 or luajit)
# Must be set before project() so vcpkg can resolve the correct dependency.
set(LUA_VERSION "5.5" CACHE STRING "Lua version to build against (5.1, 5.2, 5.3, 5.4, 5.5, luajit)")
set_property(CACHE LUA_VERSION PROPERTY STRINGS 5.1 5.2 5.3 5.4 5.5 luajit)

# The vcpkg port to build against, and the version of Lua that it implements
if(LUA_VERSION STREQUAL "luajit")
  set(LUA_PORT "luajit")
  set(LUA_ABI_VERSION "5.1")
elseif(LUA_VERSION MATCHES "^5\\.[1-5]$")
  string(REPLACE "." "" LUA_PORT "lua${LUA_VERSION}")
  set(LUA_ABI_VERSION "${LUA_VERSION}")
else()
  message(FATAL_ERROR "LUA_VERSION is \"${LUA_VERSION}\", but must be 5.1, 5.2,"
    " 5.3, 5.4, 5.5 or luajit")
endif()

# Configure vcpkg to install only the selected Lua version
set(VCPKG_MANIFEST_NO_DEFAULT_FEATURES ON)
set(VCPKG_MANIFEST_FEATURES "${LUA_PORT}" CACHE STRING "")

# Link Z3 directly into the Lua C module DLL, eliminating the libz3.dll runtime
# dependency, but share Lua itself with the program that loads the module.
set(VCPKG_OVERLAY_TRIPLETS "${CMAKE_CURRENT_LIST_DIR}/cmake/triplets" CACHE STRING "")
set(VCPKG_TARGET_TRIPLET "x64-windows-lua-module" CACHE STRING "")

include(vcpkg_bootstrap)

project(lua-z3
  VERSION 0.1.3
  DESCRIPTION "Lua bindings for the Z3 theorem prover"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# A Lua error leaves C++ functions through the C functions of Lua. By default
# (/EHsc) MSVC takes it that C functions never do so, and may then destroy
# objects that have not been created.
if(MSVC)
  string(REPLACE "/EHsc" "/EHs" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif()

# A binary rock must not need the Visual C++ runtime to be installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Find and include Targets library (provides cpp_library, cpp_binary, etc.)
find_package(Targets 0.15.0 CONFIG REQUIRED)
include(Targets)

# Find dependencies
if(LUA_VERSION STREQUAL "luajit")
  # The luajit port has no CMake package.
  find_path(LUAJIT_INCLUDE_DIR luajit.h PATH_SUFFIXES luajit REQUIRED)
  find_library(LUAJIT_LIBRARY NAMES luajit-5.1 lua51 REQUIRED)
  add_library(luajit::luajit UNKNOWN IMPORTED)
  set_target_properties(luajit::luajit PROPERTIES
    IMPORTED_LOCATION "${LUAJIT_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${LUAJIT_INCLUDE_DIR}"
  )
else()
  find_package(${LUA_PORT} CONFIG REQUIRED)
endif()
find_package(luawrapper REQUIRED)
find_package(Z3 CONFIG REQUIRED)

# Import all source directories
import_all("${CMAKE_CURRENT_LIST_DIR}/Source")

# Installation
option(LUA_Z3_ENABLE_INSTALL "Enable installation rules" ON)
if(LUA_Z3_ENABLE_INSTALL)
  include(GNUInstallDirs)

  # Install the Lua module
  install(TARGETS lua_z3
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/lua/${LUA_ABI_VERSION}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  )
endif()
