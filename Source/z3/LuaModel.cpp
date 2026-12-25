#include "z3/LuaModel.hpp"

#include "z3/Binding.hpp"

static z3::model* checkModel(lua_State* L, int index) {
  return luaW_check<z3::model>(L, index);
}

// Evaluate an expression in this model
static int Model_eval(lua_State* L) {
  auto* model = checkModel(L, 1);
  auto* expr = luaz3::checkExpr(L, 2, model->ctx());
  bool model_completion = lua_toboolean(L, 3);
  return luaz3::push<z3::expr>(L, model->eval(*expr, model_completion));
}

// Get the number of constants in the model
static int Model_num_consts(lua_State* L) {
  auto* model = checkModel(L, 1);
  lua_pushinteger(L, model->num_consts());
  return 1;
}

// Get the number of functions in the model
static int Model_num_funcs(lua_State* L) {
  auto* model = checkModel(L, 1);
  lua_pushinteger(L, model->num_funcs());
  return 1;
}

// Get the number of uninterpreted sorts that the model gives a meaning to
static int Model_num_sorts(lua_State* L) {
  auto* model = checkModel(L, 1);
  unsigned count = Z3_model_get_num_sorts(model->ctx(), *model);
  model->check_error();
  lua_pushinteger(L, count);
  return 1;
}

// Get a constant declaration by index
static int Model_get_const_decl(lua_State* L) {
  auto* model = checkModel(L, 1);
  unsigned index = luaz3::checkUnsigned(L, 2);  // Lua is 1-indexed
  if (index < 1 || index > model->num_consts()) {
    return luaL_error(L, "index out of range");
  }
  z3::func_decl decl = model->get_const_decl(index - 1);
  // Return the name and value as a table
  lua_newtable(L);
  lua_pushstring(L, decl.name().str().c_str());
  lua_setfield(L, -2, "name");
  luaz3::push<z3::expr>(L, model->get_const_interp(decl));
  lua_setfield(L, -2, "value");
  return 1;
}

// Iterator for constants
static int Model_consts_iterator(lua_State* L) {
  auto* model = luaW_check<z3::model>(L, lua_upvalueindex(1));
  unsigned index = static_cast<unsigned>(lua_tointeger(L, lua_upvalueindex(2)));
  if (index >= model->num_consts()) {
    return 0;
  }
  z3::func_decl decl = model->get_const_decl(index);
  lua_pushstring(L, decl.name().str().c_str());
  luaz3::push<z3::expr>(L, model->get_const_interp(decl));
  // Update index
  lua_pushinteger(L, index + 1);
  lua_replace(L, lua_upvalueindex(2));
  return 2;
}

static int Model_consts(lua_State* L) {
  luaW_check<z3::model>(L, 1);
  lua_pushvalue(L, 1);  // model
  lua_pushinteger(L, 0);  // index
  lua_pushcclosure(L, luaz3::guarded<Model_consts_iterator>, 2);
  return 1;
}

// Whether a Lua number can hold an integer. Before Lua 5.3, every number is a
// double.
static bool fitsLuaNumber(int64_t value) {
#if LUA_VERSION_NUM >= 503
  return value >= LUA_MININTEGER && value <= LUA_MAXINTEGER;
#else
  constexpr int64_t kLimit = int64_t{1} << 53;
  return value >= -kLimit && value <= kLimit;
#endif
}

// Get the value of a constant as a Lua value (when possible)
static int Model_get_value(lua_State* L) {
  auto* model = checkModel(L, 1);
  auto* expr = luaz3::checkExpr(L, 2, model->ctx());
  z3::expr result = model->eval(*expr, true);
  int64_t value;
  if (result.is_true()) {
    lua_pushboolean(L, 1);
  } else if (result.is_false()) {
    lua_pushboolean(L, 0);
  } else if (result.is_bool()) {
    lua_pushnil(L);
  } else if (result.is_numeral_i64(value) && fitsLuaNumber(value)) {
    lua_pushinteger(L, static_cast<lua_Integer>(value));
  } else {
    lua_pushstring(L, result.to_string().c_str());
  }
  return 1;
}

static int Model_tostring(lua_State* L) {
  auto* model = checkModel(L, 1);
  lua_pushstring(L, model->to_string().c_str());
  return 1;
}

static luaL_Reg modelTable[] = {
    {NULL, NULL}
};

static luaL_Reg modelMetatable[] = {
    {"eval", luaz3::guarded<Model_eval>},
    {"get_value", luaz3::guarded<Model_get_value>},
    {"num_consts", luaz3::guarded<Model_num_consts>},
    {"num_funcs", luaz3::guarded<Model_num_funcs>},
    {"num_sorts", luaz3::guarded<Model_num_sorts>},
    {"get_const_decl", luaz3::guarded<Model_get_const_decl>},
    {"consts", luaz3::guarded<Model_consts>},
    {"__tostring", luaz3::guarded<Model_tostring>},
    {NULL, NULL}
};

int luaopen_z3_model(lua_State* L) {
  luaW_setfuncs<z3::model>(
      L,
      "z3.model",
      modelTable,
      modelMetatable,
      nullptr,
      luaz3::deallocate<z3::model>
  );
  return 1;
}
