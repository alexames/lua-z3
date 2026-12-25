#include "z3/LuaExpr.hpp"

#include "z3/Binding.hpp"

static z3::expr* checkExpr(lua_State* L, int index) {
  return luaW_check<z3::expr>(L, index);
}

// Get the sort of this expression
static int Expr_get_sort(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  return luaz3::push<z3::sort>(L, expr->get_sort());
}

// Check if expression is of a particular kind
static int Expr_is_bool(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  lua_pushboolean(L, expr->is_bool());
  return 1;
}

static int Expr_is_int(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  lua_pushboolean(L, expr->is_int());
  return 1;
}

static int Expr_is_real(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  lua_pushboolean(L, expr->is_real());
  return 1;
}

static int Expr_is_arith(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  lua_pushboolean(L, expr->is_arith());
  return 1;
}

static int Expr_is_bv(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  lua_pushboolean(L, expr->is_bv());
  return 1;
}

static int Expr_is_const(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  lua_pushboolean(L, expr->is_const());
  return 1;
}

// Simplify expression
static int Expr_simplify(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  return luaz3::push<z3::expr>(L, expr->simplify());
}

// Substitute variables
static int Expr_substitute(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  auto* from = luaz3::checkExpr(L, 2, expr->ctx());
  auto* to = luaz3::checkExpr(L, 3, expr->ctx());
  z3::expr_vector from_vec(from->ctx());
  z3::expr_vector to_vec(from->ctx());
  from_vec.push_back(*from);
  to_vec.push_back(*to);
  return luaz3::push<z3::expr>(L, expr->substitute(from_vec, to_vec));
}

// Arithmetic operations
static int Expr_add(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a + b; });
}

static int Expr_sub(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a - b; });
}

static int Expr_mul(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a * b; });
}

static int Expr_div(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a / b; });
}

static int Expr_mod(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return z3::mod(a, b); });
}

static int Expr_unm(lua_State* L) {
  auto* a = checkExpr(L, 1);
  return luaz3::push<z3::expr>(L, -(*a));
}

static int Expr_pow(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return z3::pw(a, b); });
}

// Comparison operations (return expressions, not booleans!)
static int Expr_eq(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a == b; });
}

static int Expr_ne(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a != b; });
}

static int Expr_lt(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a < b; });
}

static int Expr_le(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a <= b; });
}

static int Expr_gt(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a > b; });
}

static int Expr_ge(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a >= b; });
}

// Logical operations
static int Expr_land(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a && b; });
}

static int Expr_lor(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a || b; });
}

static int Expr_lnot(lua_State* L) {
  auto* a = checkExpr(L, 1);
  return luaz3::push<z3::expr>(L, !(*a));
}

static int Expr_implies(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return z3::implies(a, b); });
}

static int Expr_ite(lua_State* L) {
  auto* cond = checkExpr(L, 1);
  auto* then_expr = luaz3::checkOperand(L, 2, 3);
  auto* else_expr = luaz3::checkOperand(L, 3, 2);
  luaz3::checkExpr(L, 2, cond->ctx());
  luaz3::checkExpr(L, 3, cond->ctx());
  return luaz3::push<z3::expr>(L, z3::ite(*cond, *then_expr, *else_expr));
}

// Bitvector operations
static int Expr_bvand(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a & b; });
}

static int Expr_bvor(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a | b; });
}

static int Expr_bvxor(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return a ^ b; });
}

static int Expr_bvnot(lua_State* L) {
  auto* a = checkExpr(L, 1);
  return luaz3::push<z3::expr>(L, ~(*a));
}

static int Expr_bvshl(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return z3::shl(a, b); });
}

static int Expr_bvshr(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return z3::lshr(a, b); });
}

static int Expr_bvashr(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return z3::ashr(a, b); });
}

// Extract bits from bitvector
static int Expr_extract(lua_State* L) {
  auto* a = checkExpr(L, 1);
  unsigned high = luaz3::checkUnsigned(L, 2);
  unsigned low = luaz3::checkUnsigned(L, 3);
  return luaz3::push<z3::expr>(L, a->extract(high, low));
}

// Concatenate bitvectors
static int Expr_concat(lua_State* L) {
  return luaz3::binary(L, [](z3::expr& a, z3::expr& b) { return z3::concat(a, b); });
}

static int Expr_tostring(lua_State* L) {
  auto* expr = checkExpr(L, 1);
  lua_pushstring(L, expr->to_string().c_str());
  return 1;
}

static luaL_Reg exprTable[] = {
    {NULL, NULL}
};

static luaL_Reg exprMetatable[] = {
    // Type queries
    {"get_sort", luaz3::guarded<Expr_get_sort>},
    {"is_bool", luaz3::guarded<Expr_is_bool>},
    {"is_int", luaz3::guarded<Expr_is_int>},
    {"is_real", luaz3::guarded<Expr_is_real>},
    {"is_arith", luaz3::guarded<Expr_is_arith>},
    {"is_bv", luaz3::guarded<Expr_is_bv>},
    {"is_const", luaz3::guarded<Expr_is_const>},
    // Transformations
    {"simplify", luaz3::guarded<Expr_simplify>},
    {"substitute", luaz3::guarded<Expr_substitute>},
    // Arithmetic metamethods
    {"__add", luaz3::guarded<Expr_add>},
    {"__sub", luaz3::guarded<Expr_sub>},
    {"__mul", luaz3::guarded<Expr_mul>},
    {"__div", luaz3::guarded<Expr_div>},
    {"__mod", luaz3::guarded<Expr_mod>},
    {"__unm", luaz3::guarded<Expr_unm>},
    {"__pow", luaz3::guarded<Expr_pow>},
    // Comparison (return z3 expressions)
    {"eq", luaz3::guarded<Expr_eq>},
    {"ne", luaz3::guarded<Expr_ne>},
    {"lt", luaz3::guarded<Expr_lt>},
    {"le", luaz3::guarded<Expr_le>},
    {"gt", luaz3::guarded<Expr_gt>},
    {"ge", luaz3::guarded<Expr_ge>},
    // Logical operations
    {"land", luaz3::guarded<Expr_land>},
    {"lor", luaz3::guarded<Expr_lor>},
    {"lnot", luaz3::guarded<Expr_lnot>},
    {"implies", luaz3::guarded<Expr_implies>},
    {"ite", luaz3::guarded<Expr_ite>},
    // Bitvector operations
    {"bvand", luaz3::guarded<Expr_bvand>},
    {"bvor", luaz3::guarded<Expr_bvor>},
    {"bvxor", luaz3::guarded<Expr_bvxor>},
    {"bvnot", luaz3::guarded<Expr_bvnot>},
    {"bvshl", luaz3::guarded<Expr_bvshl>},
    {"bvshr", luaz3::guarded<Expr_bvshr>},
    {"bvashr", luaz3::guarded<Expr_bvashr>},
    {"extract", luaz3::guarded<Expr_extract>},
    {"concat", luaz3::guarded<Expr_concat>},
    // String representation
    {"__tostring", luaz3::guarded<Expr_tostring>},
    {NULL, NULL}
};

int luaopen_z3_expr(lua_State* L) {
  luaW_setfuncs<z3::expr>(
      L,
      "z3.expr",
      exprTable,
      exprMetatable,
      nullptr,
      luaz3::deallocate<z3::expr>
  );
  return 1;
}
