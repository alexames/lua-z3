#include "z3/Binding.hpp"
#include "z3/FindLua.hpp"
#include "z3/Lua.hpp"
#include "z3/LuaContext.hpp"
#include "z3/LuaSolver.hpp"
#include "z3/LuaExpr.hpp"
#include "z3/LuaSort.hpp"
#include "z3/LuaModel.hpp"

// Checks that every argument is an expression of the same context.
static z3::expr* checkExprs(lua_State* L, int least, const char* message) {
  if (lua_gettop(L) < least) {
    luaL_error(L, "%s", message);
  }
  auto* first = luaW_check<z3::expr>(L, 1);
  for (int i = 2; i <= lua_gettop(L); ++i) {
    luaz3::checkExpr(L, i, first->ctx());
  }
  return first;
}

// Combines the arguments with a binary operator, from left to right.
template <typename Function>
static int fold(lua_State* L, int least, const char* message,
                Function function) {
  z3::expr result = *checkExprs(L, least, message);
  for (int i = 2; i <= lua_gettop(L); ++i) {
    result = luaz3::checked(function(result, *luaW_to<z3::expr>(L, i)));
  }
  return luaz3::push<z3::expr>(L, result);
}

// Helper functions for creating expressions from Lua values
static int z3_And(lua_State* L) {
  return fold(L, 2, "z3.And requires at least 2 arguments",
              [](z3::expr& a, z3::expr& b) { return a && b; });
}

static int z3_Or(lua_State* L) {
  return fold(L, 2, "z3.Or requires at least 2 arguments",
              [](z3::expr& a, z3::expr& b) { return a || b; });
}

static int z3_Not(lua_State* L) {
  auto* expr = luaW_check<z3::expr>(L, 1);
  return luaz3::push<z3::expr>(L, !(*expr));
}

static int z3_Implies(lua_State* L) {
  auto* a = luaW_check<z3::expr>(L, 1);
  auto* b = luaz3::checkExpr(L, 2, a->ctx());
  return luaz3::push<z3::expr>(L, z3::implies(*a, *b));
}

static int z3_Ite(lua_State* L) {
  auto* cond = luaW_check<z3::expr>(L, 1);
  auto* then_expr = luaz3::checkExpr(L, 2, cond->ctx());
  auto* else_expr = luaz3::checkExpr(L, 3, cond->ctx());
  return luaz3::push<z3::expr>(L, z3::ite(*cond, *then_expr, *else_expr));
}

static int z3_Distinct(lua_State* L) {
  auto* first =
      checkExprs(L, 2, "z3.Distinct requires at least 2 arguments");
  z3::expr_vector vec(first->ctx());
  for (int i = 1; i <= lua_gettop(L); ++i) {
    vec.push_back(*luaW_to<z3::expr>(L, i));
  }
  return luaz3::push<z3::expr>(L, z3::distinct(vec));
}

// Arithmetic helpers
static int z3_Sum(lua_State* L) {
  return fold(L, 1, "z3.Sum requires at least 1 argument",
              [](z3::expr& a, z3::expr& b) { return a + b; });
}

static int z3_Product(lua_State* L) {
  return fold(L, 1, "z3.Product requires at least 1 argument",
              [](z3::expr& a, z3::expr& b) { return a * b; });
}

// Module-level functions
static luaL_Reg z3Functions[] = {
    {"And", luaz3::guarded<z3_And>},
    {"Or", luaz3::guarded<z3_Or>},
    {"Not", luaz3::guarded<z3_Not>},
    {"Implies", luaz3::guarded<z3_Implies>},
    {"Ite", luaz3::guarded<z3_Ite>},
    {"Distinct", luaz3::guarded<z3_Distinct>},
    {"Sum", luaz3::guarded<z3_Sum>},
    {"Product", luaz3::guarded<z3_Product>},
    {NULL, NULL}
};

// Context constructor wrapper
static int z3_Context(lua_State* L) {
  luaz3::pushNewContext(L);
  return 1;
}

// Solver constructor wrapper
static int z3_Solver(lua_State* L) {
  auto* ctx = luaW_check<z3::context>(L, 1);
  return luaz3::push<z3::solver>(L, z3::solver(*ctx));
}

#if LUA_VERSION_NUM == 501
// Lua 5.1 crashes, later and somewhere else, if the module uses another copy of
// Lua than the program does. Lua 5.2 checks for that by itself; here, compare
// the addresses of two functions that each copy has. A program may replace one
// of them, so both have to differ.
static bool usesAnotherLua(lua_State* L) {
  lua_State* own = luaL_newstate();
  if (own == NULL) return false;
  luaL_openlibs(own);
  void* userdata = NULL;
  bool differs = lua_getallocf(L, &userdata) != lua_getallocf(own, &userdata);
  lua_CFunction functions[2];
  lua_State* states[2] = {L, own};
  for (int i = 0; i < 2; ++i) {
    lua_getfield(states[i], LUA_REGISTRYINDEX, "_LOADED");
    lua_getfield(states[i], -1, "string");
    if (lua_istable(states[i], -1)) {
      lua_getfield(states[i], -1, "rep");
    } else {
      lua_pushnil(states[i]);
    }
    functions[i] = lua_tocfunction(states[i], -1);
    lua_pop(states[i], 3);
  }
  lua_close(own);
  return differs && functions[0] != NULL && functions[0] != functions[1];
}
#endif

// LUA_Z3_STATIC: linked into the program, which has nothing to export.
#if defined(_WIN32) && !defined(LUA_Z3_STATIC)
#define LUA_Z3_EXPORT __declspec(dllexport)
#elif defined(__GNUC__)
#define LUA_Z3_EXPORT __attribute__((visibility("default")))
#else
#define LUA_Z3_EXPORT
#endif

extern "C" {

LUA_Z3_EXPORT int luaopen_z3_native(lua_State* L) {
  // rock/z3.lua raises an error before this. Raising one takes a Lua.
  if (!luaz3::hasLua()) return 0;
#if LUA_VERSION_NUM == 501
  if (usesAnotherLua(L)) {
    return luaL_error(L, "z3_native uses another copy of Lua than this program:"
                         " run it with a Lua that uses the same lua51.dll");
  }
#endif

  // Register all types (sets up metatables for luaW_push/luaW_check).
  // Each call leaves a type table on the stack; pop them since the module
  // table below is the only thing we return.
  luaopen_z3_context(L);
  luaopen_z3_solver(L);
  luaopen_z3_expr(L);
  luaopen_z3_sort(L);
  luaopen_z3_model(L);
  lua_pop(L, 5);

  // Create the z3 module table
  lua_newtable(L);

  // Add the Context constructor
  lua_pushcfunction(L, luaz3::guarded<z3_Context>);
  lua_setfield(L, -2, "Context");

  // Add the Solver constructor
  lua_pushcfunction(L, luaz3::guarded<z3_Solver>);
  lua_setfield(L, -2, "Solver");

  // Add module-level functions
#if LUA_VERSION_NUM >= 502
  luaL_setfuncs(L, z3Functions, 0);
#else
  luaL_register(L, NULL, z3Functions);
#endif

  return 1;
}

LUA_Z3_EXPORT int luaopen_z3(lua_State* L) {
  return luaopen_z3_native(L);
}

}  // extern "C"
