cpp_library(
  TARGET lua_z3
  SHARED
  SOURCES
    PUBLIC
      z3/Binding.hpp
      z3/Lua.hpp
      z3/LuaContext.hpp
      z3/LuaSolver.hpp
      z3/LuaExpr.hpp
      z3/LuaSort.hpp
      z3/LuaModel.hpp
    PRIVATE
      "Binding.cpp"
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
