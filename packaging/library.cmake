# LUA_PORT is the vcpkg port of the Lua to use: lua51 to lua55, or luajit.

set(LUA_PORT "lua55" CACHE STRING "lua51, lua52, lua53, lua54, lua55 or luajit")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}")
if(LUA_PORT STREQUAL "luajit")
  include(lua-z3-luajit)
else()
  find_package(${LUA_PORT} CONFIG REQUIRED)
endif()
# Not find_package: the package of luawrapper needs fmt, its headers do not.
find_path(LUAWRAPPER_INCLUDE_DIR luawrapper.hpp REQUIRED)
find_package(Z3 CONFIG REQUIRED)

add_library(lua-z3 STATIC ${sources})
add_library(lua-z3::lua-z3 ALIAS lua-z3)
lua_z3_configure(lua-z3)
target_compile_definitions(lua-z3 PRIVATE LUA_Z3_STATIC)
target_include_directories(lua-z3 PRIVATE "${LUAWRAPPER_INCLUDE_DIR}")
target_include_directories(lua-z3 PUBLIC
  "$<BUILD_INTERFACE:${LUA_Z3_ROOT}/include>" "$<INSTALL_INTERFACE:include>")
target_link_libraries(lua-z3
  PUBLIC ${LUA_PORT}::${LUA_PORT}
  PRIVATE z3::libz3)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
set(config_dir "${CMAKE_INSTALL_DATADIR}/lua-z3")
configure_file(lua-z3-config.cmake.in lua-z3-config.cmake @ONLY)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/lua-z3-config-version.cmake"
  COMPATIBILITY SameMinorVersion)
install(TARGETS lua-z3 EXPORT lua-z3-targets
  ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
install(FILES "${LUA_Z3_ROOT}/include/lua_z3.h"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(EXPORT lua-z3-targets NAMESPACE lua-z3:: DESTINATION "${config_dir}")
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/lua-z3-config.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/lua-z3-config-version.cmake"
  lua-z3-luajit.cmake
  DESTINATION "${config_dir}")
