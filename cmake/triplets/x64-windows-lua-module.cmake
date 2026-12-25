# For a Lua C module: every dependency is linked into the module, except Lua.
#
# A module must use the Lua library of the program that loads it, so Lua is a
# DLL that the two share. With a second copy linked into the module, Lua 5.2
# refuses to load it ("multiple Lua VMs detected"), and Lua 5.1 crashes when it
# frees a table that the other copy made.
set(VCPKG_TARGET_ARCHITECTURE x64)
# No Visual C++ runtime to install. Nothing of the C library, such as a FILE,
# passes between the module and Lua.
set(VCPKG_CRT_LINKAGE static)
# Rocks are release builds, and Z3 takes long to build.
set(VCPKG_BUILD_TYPE release)
set(VCPKG_LIBRARY_LINKAGE static)
if(PORT MATCHES "^lua(5[0-9]|jit)$")
  set(VCPKG_LIBRARY_LINKAGE dynamic)
endif()

# These ports build a static library regardless of the linkage, and do not
# export the API from a shared one.
if(PORT MATCHES "^lua5[2-5]$")
  set(VCPKG_CMAKE_CONFIGURE_OPTIONS "-DLUA_LIBRARY_TYPE=SHARED")
  set(VCPKG_C_FLAGS "-DLUA_BUILD_AS_DLL")
  set(VCPKG_CXX_FLAGS "-DLUA_BUILD_AS_DLL")
endif()
