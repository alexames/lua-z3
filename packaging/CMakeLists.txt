# Builds lua-z3 for the package managers. The CMakeLists.txt in the root is for
# development: it gets the dependencies itself, which a package must not do.
#
# With LUA_Z3_ROCK, builds the module that Lua loads, for LuaRocks. The rockspec
# passes the variables. Otherwise builds a static library that a C++ program
# with Lua in it links, for vcpkg.

cmake_minimum_required(VERSION 3.21)
project(lua-z3 VERSION 0.1.3 LANGUAGES CXX)

option(LUA_Z3_ROCK "Build the module that Lua loads" OFF)

get_filename_component(LUA_Z3_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
file(GLOB sources CONFIGURE_DEPENDS "${LUA_Z3_ROOT}/Source/z3/*.cpp")

# A Lua error leaves C++ functions through the C functions of Lua; see the
# CMakeLists.txt in the root.
if(MSVC)
  string(REPLACE "/EHsc" "/EHs" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif()

function(lua_z3_configure target)
  target_compile_features(${target} PUBLIC cxx_std_20)
  target_include_directories(${target} PRIVATE
    "${LUA_Z3_ROOT}/Source/z3/Include")
endfunction()

if(LUA_Z3_ROCK)
  include(rock.cmake)
else()
  include(library.cmake)
endif()
