#ifndef LUA_Z3_FIND_LUA_HPP_
#define LUA_Z3_FIND_LUA_HPP_

namespace luaz3 {

// Whether there is a Lua that the module can use; see FindLua.cpp.
#ifdef LUA_Z3_LUA_DLL
bool hasLua();
#else
inline bool hasLua() { return true; }
#endif

}  // namespace luaz3

#endif  // LUA_Z3_FIND_LUA_HPP_
