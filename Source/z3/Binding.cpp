#include "z3/Binding.hpp"

#include <algorithm>
#include <atomic>
#include <charconv>
#include <climits>
#include <cmath>
#include <string>

namespace luaz3 {

namespace {

// Contexts not freed yet, in every Lua state, and how many there may be before
// the next one collects garbage.
constexpr int kMinimumLimit = 32;
std::atomic<int> liveContexts = 0;
std::atomic<int> contextLimit = kMinimumLimit;

// Reads an integer, if the value is a number that is exactly one.
bool toInteger(lua_State* L, int index, int64_t* result) {
#if LUA_VERSION_NUM >= 503
  int isInteger = 0;
  *result = static_cast<int64_t>(lua_tointegerx(L, index, &isInteger));
  return isInteger != 0;
#else
  if (!lua_isnumber(L, index)) return false;
  double number = lua_tonumber(L, index);
  // The comparisons are false for NaN.
  if (!(number >= -0x1p63 && number < 0x1p63)) return false;
  if (number != std::floor(number)) return false;
  *result = static_cast<int64_t>(number);
  return true;
#endif
}

// The digits of a finite number without an exponent, which Z3 does not read.
std::string decimal(double number) {
  char digits[512];
  auto end = std::to_chars(digits, digits + sizeof(digits), number,
                           std::chars_format::fixed);
  return std::string(digits, end.ptr);
}

z3::expr numeral(z3::context& context, const std::string& text,
                 const z3::sort& sort) {
  Z3_ast ast = Z3_mk_numeral(context, text.c_str(), sort);
  context.check_error();
  return z3::expr(context, ast);
}

// The number at an index, as a value of the real sort.
z3::expr realNumeral(lua_State* L, int index, z3::context& context) {
  int64_t integer = 0;
  if (toInteger(L, index, &integer)) {
    return numeral(context, std::to_string(integer), context.real_sort());
  }
  double number = lua_tonumber(L, index);
  luaL_argcheck(L, std::isfinite(number), index, "number is not finite");
  return numeral(context, decimal(number), context.real_sort());
}

}  // namespace

void retain(z3::context& context) {
  ++static_cast<Context&>(context).references;
}

void release(z3::context& context) {
  auto& counted = static_cast<Context&>(context);
  if (--counted.references == 0) {
    delete &counted;
    --liveContexts;
  }
}

void pushNewContext(lua_State* L) {
  if (liveContexts >= contextLimit) {
    lua_gc(L, LUA_GCCOLLECT, 0);
    contextLimit = std::max(kMinimumLimit, 2 * liveContexts.load());
  }
  z3::context* context = new Context();
  ++liveContexts;
  retain(*context);
  luaW_push<z3::context>(L, context);
  luaW_hold<z3::context>(L, context);
}

int64_t checkInteger(lua_State* L, int index) {
  int64_t result = 0;
  luaL_checknumber(L, index);
  if (!toInteger(L, index, &result)) {
    luaL_argerror(L, index, "number has no integer representation");
  }
  return result;
}

unsigned checkUnsigned(lua_State* L, int index) {
  int64_t result = checkInteger(L, index);
  if (result < 0 || result > UINT_MAX) {
    luaL_argerror(L, index, "number out of range");
  }
  return static_cast<unsigned>(result);
}

z3::expr checkReal(lua_State* L, int index, z3::context& context) {
  if (lua_type(L, index) != LUA_TNUMBER) {
    return context.real_val(luaL_checkstring(L, index));
  }
  if (!lua_isnoneornil(L, index + 1)) {
    int64_t numerator = checkInteger(L, index);
    int64_t denominator = checkInteger(L, index + 1);
    luaL_argcheck(L, denominator != 0, index + 1, "denominator is zero");
    std::string text = std::to_string(numerator);
    std::string divisor = std::to_string(denominator);
    if (denominator < 0) {
      divisor.erase(0, 1);
      if (numerator < 0) {
        text.erase(0, 1);
      } else if (numerator > 0) {
        text.insert(0, "-");
      }
    }
    return numeral(context, text + "/" + divisor, context.real_sort());
  }
  return realNumeral(L, index, context);
}

z3::expr* checkExpr(lua_State* L, int index, z3::context& context) {
  z3::expr* expr = luaW_check<z3::expr>(L, index);
  luaL_argcheck(L, &expr->ctx() == &context, index,
                "belongs to a different z3.context");
  return expr;
}

z3::expr* checkOperand(lua_State* L, int index, int other) {
  if (lua_type(L, index) == LUA_TNUMBER && luaW_is<z3::expr>(L, other)) {
    z3::expr* model = luaW_check<z3::expr>(L, other);
    z3::context& context = model->ctx();
    if (model->is_real()) {
      push<z3::expr>(L, realNumeral(L, index, context));
      lua_replace(L, index);
    } else if (model->is_int() || model->is_bv()) {
      int64_t integer = checkInteger(L, index);
      push<z3::expr>(L, numeral(context, std::to_string(integer),
                                model->get_sort()));
      lua_replace(L, index);
    }
  }
  return luaW_check<z3::expr>(L, index);
}

}  // namespace luaz3
