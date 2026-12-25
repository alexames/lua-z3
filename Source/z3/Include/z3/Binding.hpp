#ifndef LUA_Z3_BINDING_HPP_
#define LUA_Z3_BINDING_HPP_

#include "z3/Lua.hpp"

#include <cstdint>
#include <exception>
#include <type_traits>

// What every binding needs: objects that keep their context alive, C++
// exceptions turned into Lua errors, and arguments checked in the same way on
// every version of Lua.
//
// A Lua error may leave a C function by longjmp, which can skip destructors.
// So a binding checks all of its arguments before it creates a C++ object.

namespace luaz3 {

// A context that counts the Lua objects that use it, its own included. Lua may
// collect the context first, but Z3 needs it to free the others.
class Context : public z3::context {
 public:
  int references = 0;
};

// Creates a context, first collecting garbage if there are many. Lua sees only
// a few bytes of the megabytes that each takes.
void pushNewContext(lua_State* L);

void retain(z3::context& context);
void release(z3::context& context);

template <typename T>
void deallocate(lua_State*, T* object) {
  z3::context& context = object->ctx();
  delete object;
  release(context);
}

// Throws if an operator of z3++.h does not support the sorts of its operands.
inline const z3::expr& checked(const z3::expr& expr) {
  if (static_cast<Z3_ast>(expr) == nullptr) {
    throw z3::exception("operator does not support these sorts");
  }
  return expr;
}

// Pushes a copy of a Z3 object, which Lua owns.
template <typename T>
int push(lua_State* L, const T& value) {
  if constexpr (std::is_same_v<T, z3::expr>) checked(value);
  T* object = new T(value);
  retain(object->ctx());
  luaW_push<T>(L, object);
  luaW_hold<T>(L, object);
  return 1;
}

// Calls a binding, and raises an exception from Z3 as a Lua error. Never
// catches everything, because LuaJIT raises its own errors as exceptions.
template <lua_CFunction function>
int guarded(lua_State* L) {
  try {
    return function(L);
  } catch (const z3::exception& e) {
    lua_pushstring(L, e.msg());
  } catch (const std::exception& e) {
    lua_pushstring(L, e.what());
  }
  return luaL_error(L, "z3 error: %s", lua_tostring(L, -1));
}

// The integer at an index, which has to be exact: before Lua 5.3,
// luaL_checkinteger drops the fraction of a number.
int64_t checkInteger(lua_State* L, int index);
unsigned checkUnsigned(lua_State* L, int index);

// The real number at an index, with an optional denominator after it.
z3::expr checkReal(lua_State* L, int index, z3::context& context);

// The expression at an index, which has to belong to the context.
z3::expr* checkExpr(lua_State* L, int index, z3::context& context);

// The expression at an index. If a number is there and an expression at the
// index `other`, replaces the number by a value of that expression's sort.
z3::expr* checkOperand(lua_State* L, int index, int other);

// Calls a function on the two operands of a binary operation.
template <typename Function>
int binary(lua_State* L, Function function) {
  z3::expr* a = checkOperand(L, 1, 2);
  z3::expr* b = checkOperand(L, 2, 1);
  checkExpr(L, 2, a->ctx());
  return push<z3::expr>(L, function(*a, *b));
}

}  // namespace luaz3

#endif  // LUA_Z3_BINDING_HPP_
