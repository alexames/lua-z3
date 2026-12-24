#ifndef LUA_Z3_LUA_HPP_
#define LUA_Z3_LUA_HPP_

#include "luawrapper.hpp"
#include "luawrapperutil.hpp"
extern "C" {
#include "lauxlib.h"
#include "lua.h"
#include "luaconf.h"
#include "lualib.h"
}

// z3++.h asserts that operands have the right sorts, which would end the
// program. Without its assertions, Z3 reports an error, or an operator returns
// a null expression, which luaz3::checked reports.
#pragma push_macro("NDEBUG")
#undef NDEBUG
#define NDEBUG
#include <z3++.h>
#pragma pop_macro("NDEBUG")
#include <cassert>

#endif  // LUA_Z3_LUA_HPP_
