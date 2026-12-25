// Finds the Lua that this module uses, on Windows, where the module is linked
// to a DLL by its name. Windows would load any DLL of that name on the PATH,
// and a second copy of Lua crashes the program, often much later.
//
// LUA_Z3_LUA_DLL: the name, such as "lua54.dll", which is loaded when the first
// function in it is called (/DELAYLOAD).

#ifdef LUA_Z3_LUA_DLL

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
// After windows.h
#include <delayimp.h>

#include <string>

#include "z3/Lua.hpp"

namespace {

// The Lua of the program: a DLL that it has loaded, or the program itself if
// it exports the Lua API.
HMODULE findProgramLua() {
  if (HMODULE lua = GetModuleHandleA(LUA_Z3_LUA_DLL)) return lua;
  // The name in LuaBinaries, such as lua5.4.dll.
  std::string dotted = LUA_Z3_LUA_DLL;
  dotted.insert(dotted.find('5') + 1, ".");
  if (HMODULE lua = GetModuleHandleA(dotted.c_str())) return lua;
  HMODULE program = GetModuleHandleA(NULL);
  if (GetProcAddress(program, "lua_gettop") != NULL) return program;
  return NULL;
}

// The DLL beside this module, for a program with Lua built in. Only from Lua
// 5.3 on can two copies of Lua share a state.
HMODULE loadOwnLua() {
#if LUA_VERSION_NUM >= 503
  HMODULE self = NULL;
  if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                              GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                          reinterpret_cast<LPCSTR>(&loadOwnLua), &self)) {
    return NULL;
  }
  std::wstring path(32768, L'\0');
  path.resize(GetModuleFileNameW(self, path.data(),
                                 static_cast<DWORD>(path.size())));
  std::string name = LUA_Z3_LUA_DLL;
  path.resize(path.find_last_of(L"\\/") + 1);
  path.append(name.begin(), name.end());
  return LoadLibraryW(path.c_str());
#else
  return NULL;
#endif
}

HMODULE findLua() {
  static HMODULE lua = NULL;
  if (lua == NULL) lua = findProgramLua();
  if (lua == NULL) lua = loadOwnLua();
  return lua;
}

FARPROC WINAPI onDelayLoad(unsigned event, DelayLoadInfo* info) {
  if (event == dliNotePreLoadLibrary &&
      lstrcmpiA(info->szDll, LUA_Z3_LUA_DLL) == 0) {
    return reinterpret_cast<FARPROC>(findLua());
  }
  return NULL;
}

}  // namespace

extern "C" const PfnDliHook __pfnDliNotifyHook2 = onDelayLoad;

// For rock/z3.lua, before it requires this module: returns its argument if
// there is a Lua to use, else nothing. Without one it cannot call any function
// of Lua, not even to raise an error.
extern "C" __declspec(dllexport) int luaz3_find_lua(lua_State*) {
  return findLua() != NULL ? 1 : 0;
}

#endif  // LUA_Z3_LUA_DLL
