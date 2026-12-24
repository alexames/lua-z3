#include "z3/LuaContext.hpp"

#include "z3/Binding.hpp"

// Helper to get a context pointer from the Lua stack
static z3::context* checkContext(lua_State* L, int index) {
  return luaW_check<z3::context>(L, index);
}

// Context methods

static int Context_bool_const(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  const char* name = luaL_checkstring(L, 2);
  return luaz3::push<z3::expr>(L, ctx->bool_const(name));
}

static int Context_int_const(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  const char* name = luaL_checkstring(L, 2);
  return luaz3::push<z3::expr>(L, ctx->int_const(name));
}

static int Context_real_const(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  const char* name = luaL_checkstring(L, 2);
  return luaz3::push<z3::expr>(L, ctx->real_const(name));
}

static int Context_bv_const(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  const char* name = luaL_checkstring(L, 2);
  unsigned sz = luaz3::checkUnsigned(L, 3);
  return luaz3::push<z3::expr>(L, ctx->bv_const(name, sz));
}

static int Context_string_const(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  const char* name = luaL_checkstring(L, 2);
  return luaz3::push<z3::expr>(L, ctx->string_const(name));
}

// Sort creation methods

static int Context_bool_sort(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  return luaz3::push<z3::sort>(L, ctx->bool_sort());
}

static int Context_int_sort(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  return luaz3::push<z3::sort>(L, ctx->int_sort());
}

static int Context_real_sort(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  return luaz3::push<z3::sort>(L, ctx->real_sort());
}

static int Context_bv_sort(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  unsigned sz = luaz3::checkUnsigned(L, 2);
  return luaz3::push<z3::sort>(L, ctx->bv_sort(sz));
}

static int Context_string_sort(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  return luaz3::push<z3::sort>(L, ctx->string_sort());
}

// Literal value creation

static int Context_bool_val(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  bool val = lua_toboolean(L, 2);
  return luaz3::push<z3::expr>(L, ctx->bool_val(val));
}

static int Context_int_val(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  int64_t val = luaz3::checkInteger(L, 2);
  return luaz3::push<z3::expr>(L, ctx->int_val(val));
}

static int Context_real_val(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  return luaz3::push<z3::expr>(L, luaz3::checkReal(L, 2, *ctx));
}

static int Context_bv_val(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  int64_t val = luaz3::checkInteger(L, 2);
  unsigned sz = luaz3::checkUnsigned(L, 3);
  return luaz3::push<z3::expr>(L, ctx->bv_val(val, sz));
}

static int Context_string_val(lua_State* L) {
  auto* ctx = checkContext(L, 1);
  size_t length = 0;
  const char* val = luaL_checklstring(L, 2, &length);
  return luaz3::push<z3::expr>(
      L, ctx->string_val(val, static_cast<unsigned>(length)));
}

static void Context_deallocator(lua_State*, z3::context* ctx) {
  luaz3::release(*ctx);
}

static int Context_tostring(lua_State* L) {
  lua_pushstring(L, "z3.context");
  return 1;
}

// Table of static functions (called on z3.Context)
static luaL_Reg contextTable[] = {
    {NULL, NULL}
};

// Table of instance methods (called on context objects)
static luaL_Reg contextMetatable[] = {
    // Variable creation
    {"bool_const", luaz3::guarded<Context_bool_const>},
    {"int_const", luaz3::guarded<Context_int_const>},
    {"real_const", luaz3::guarded<Context_real_const>},
    {"bv_const", luaz3::guarded<Context_bv_const>},
    {"string_const", luaz3::guarded<Context_string_const>},
    // Sort creation
    {"bool_sort", luaz3::guarded<Context_bool_sort>},
    {"int_sort", luaz3::guarded<Context_int_sort>},
    {"real_sort", luaz3::guarded<Context_real_sort>},
    {"bv_sort", luaz3::guarded<Context_bv_sort>},
    {"string_sort", luaz3::guarded<Context_string_sort>},
    // Literal values
    {"bool_val", luaz3::guarded<Context_bool_val>},
    {"int_val", luaz3::guarded<Context_int_val>},
    {"real_val", luaz3::guarded<Context_real_val>},
    {"bv_val", luaz3::guarded<Context_bv_val>},
    {"string_val", luaz3::guarded<Context_string_val>},
    // Metamethods
    {"__tostring", luaz3::guarded<Context_tostring>},
    {NULL, NULL}
};

int luaopen_z3_context(lua_State* L) {
  luaW_setfuncs<z3::context>(
      L,
      "z3.context",
      contextTable,
      contextMetatable,
      nullptr,
      Context_deallocator
  );
  return 1;
}
