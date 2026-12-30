if(LUA_VERSION STREQUAL "luajit")
  set(LUA_DLL "lua51.dll")
else()
  set(LUA_DLL "${LUA_PORT}.dll")
endif()

cpp_library(
  TARGET lua_z3
  SHARED
  SOURCES
    PUBLIC
      z3/Binding.hpp
      z3/FindLua.hpp
      z3/Lua.hpp
      z3/LuaContext.hpp
      z3/LuaSolver.hpp
      z3/LuaExpr.hpp
      z3/LuaSort.hpp
      z3/LuaModel.hpp
    PRIVATE
      Binding.cpp
      FindLua.cpp
      LuaContext.cpp
      LuaSolver.cpp
      LuaExpr.cpp
      LuaSort.cpp
      LuaModel.cpp
      LuaZ3.cpp
  DEPENDENCIES
    PUBLIC
      ${LUA_PORT}::${LUA_PORT}
      luawrapper::luawrapper
      z3::libz3
    PRIVATE
      WINDOWS delayimp
  # FindLua.cpp finds the DLL, rather than Windows.
  DEFINITIONS
    PRIVATE WINDOWS "LUA_Z3_LUA_DLL=\"${LUA_DLL}\""
  LINKOPTS
    PRIVATE WINDOWS "/DELAYLOAD:${LUA_DLL}"
  # The z3.lua wrapper does require("z3_native").
  PROPERTIES
    OUTPUT_NAME z3_native
    PREFIX ""
)
