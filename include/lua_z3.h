/* lua-z3 for programs that embed Lua: link lua-z3::lua-z3, and register the
 * module before running code that calls require("z3").
 *
 *   luaL_requiref(L, "z3", luaopen_z3, 0);    Lua 5.2 and later
 *   lua_pop(L, 1);
 *
 * On any version, or to open it only when a script requires it:
 *
 *   lua_getglobal(L, "package");
 *   lua_getfield(L, -1, "preload");
 *   lua_pushcfunction(L, luaopen_z3);
 *   lua_setfield(L, -2, "z3");
 *   lua_pop(L, 2);
 */
#ifndef LUA_Z3_H_
#define LUA_Z3_H_

#ifdef __cplusplus
extern "C" {
#endif

struct lua_State;

/* Pushes the module table. */
int luaopen_z3(struct lua_State* L);

/* The same, under the name that rock/z3.lua requires. */
int luaopen_z3_native(struct lua_State* L);

#ifdef __cplusplus
}
#endif

#endif /* LUA_Z3_H_ */
