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
      "Binding.cpp"
      "FindLua.cpp"
      "LuaContext.cpp"
      "LuaSolver.cpp"
      "LuaExpr.cpp"
      "LuaSort.cpp"
      "LuaModel.cpp"
      "LuaZ3.cpp"
  DEPENDENCIES
    PUBLIC
      ${LUA_PORT}::${LUA_PORT}
      luawrapper::luawrapper
      z3::libz3
)

# Set output name to "z3_native" — the z3.lua wrapper does require("z3_native")
set_target_properties(lua_z3 PROPERTIES
  OUTPUT_NAME "z3_native"
  PREFIX ""
)

# On Windows, Lua modules need .dll extension
if(WIN32)
  set_target_properties(lua_z3 PROPERTIES SUFFIX ".dll")
endif()

# FindLua.cpp finds the DLL, rather than Windows.
if(MSVC)
  if(LUA_VERSION STREQUAL "luajit")
    set(LUA_DLL "lua51.dll")
  else()
    set(LUA_DLL "${LUA_PORT}.dll")
  endif()
  target_compile_definitions(lua_z3 PRIVATE "LUA_Z3_LUA_DLL=\"${LUA_DLL}\"")
  target_link_libraries(lua_z3 PRIVATE delayimp)
  target_link_options(lua_z3 PRIVATE "/DELAYLOAD:${LUA_DLL}")
endif()
