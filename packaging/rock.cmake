# LUA_VERSION, LUA_INCDIR, LUA_LIBDIR, LUALIB, LUADIR, LIBDIR, Z3_INCDIR and
# Z3_LIBDIR are the variables of LuaRocks with the same names.

# luawrapper is only headers, and is not a rock.
set(LUAWRAPPER_INCLUDE_DIR "" CACHE PATH "Headers of luawrapper, or empty to download them")
if(NOT LUAWRAPPER_INCLUDE_DIR)
  set(LUAWRAPPER_VERSION 0.0.7)
  include(FetchContent)
  FetchContent_Declare(luawrapper
    URL "https://github.com/alexames/luawrapper/archive/refs/tags/v${LUAWRAPPER_VERSION}.tar.gz"
    URL_HASH "SHA256=ccddb4d76ebaaef6c76f038a3259ae90714bd94f67363e49ac7694bacc5bf53d"
    SOURCE_SUBDIR "headers-only"
  )
  FetchContent_MakeAvailable(luawrapper)
  set(LUAWRAPPER_INCLUDE_DIR "${luawrapper_SOURCE_DIR}/include")
endif()

add_library(z3_native MODULE ${sources})
lua_z3_configure(z3_native)
set_target_properties(z3_native PROPERTIES
  PREFIX ""
  INSTALL_RPATH_USE_LINK_PATH ON  # Finds a Z3 that is in a place of its own.
)
target_include_directories(z3_native PRIVATE
  "${LUAWRAPPER_INCLUDE_DIR}" "${LUA_INCDIR}")
target_include_directories(z3_native SYSTEM PRIVATE "${Z3_INCDIR}")

find_library(Z3_LIBRARY NAMES z3 libz3 PATHS "${Z3_LIBDIR}" NO_DEFAULT_PATH)
if(NOT Z3_LIBRARY)
  # Debian and others keep libraries in a directory for the architecture.
  find_library(Z3_LIBRARY NAMES z3 libz3 REQUIRED)
endif()
target_link_libraries(z3_native PRIVATE "${Z3_LIBRARY}")

# The module takes the Lua API from the program that loads it.
if(WIN32)
  target_compile_definitions(z3_native PRIVATE LUA_BUILD_AS_DLL)
  target_link_libraries(z3_native PRIVATE "${LUA_LIBDIR}/${LUALIB}")
elseif(APPLE)
  target_link_options(z3_native PRIVATE -undefined dynamic_lookup)
endif()
if(NOT WIN32)
  set_target_properties(z3_native PROPERTIES SUFFIX ".so")
endif()

install(TARGETS z3_native DESTINATION "${LIBDIR}")
install(FILES "${LUA_Z3_ROOT}/rock/z3.lua" DESTINATION "${LUADIR}")
