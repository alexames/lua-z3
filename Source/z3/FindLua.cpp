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
#include <string_view>

#include "z3/FindLua.hpp"
#include "z3/Lua.hpp"

namespace {

// The Lua of the program: the program itself if it exports the Lua API, or a
// DLL that it has loaded. In that order, since another module may have loaded a
// DLL that the program does not use.
HMODULE findProgramLua() {
  HMODULE program = GetModuleHandleA(NULL);
  if (GetProcAddress(program, "lua_gettop") != NULL) return program;
  if (HMODULE lua = GetModuleHandleA(LUA_Z3_LUA_DLL)) return lua;
  // The name in LuaBinaries, such as lua5.4.dll.
  std::string dotted = LUA_Z3_LUA_DLL;
  dotted.insert(dotted.find('5') + 1, ".");
  return GetModuleHandleA(dotted.c_str());
}

// Calls function(text) for each section of the program that is in memory, until
// that returns true. Returns whether it did.
template <typename Function>
bool anySection(Function function) {
  auto* base = reinterpret_cast<const char*>(GetModuleHandleA(NULL));
  auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
  auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
  const IMAGE_SECTION_HEADER* section = IMAGE_FIRST_SECTION(nt);
  for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
    if (!(section->Characteristics & IMAGE_SCN_MEM_READ) ||
        (section->Characteristics & IMAGE_SCN_MEM_DISCARDABLE)) {
      continue;
    }
    if (function(std::string_view(base + section->VirtualAddress,
                                  section->Misc.VirtualSize))) {
      return true;
    }
  }
  return false;
}

// Whether the Lua built into the program can share its states with the DLL
// beside this module, which is the last release of its version. That takes the
// same structures, as in lobject.h and lstate.h, and the same way to raise an
// error.
bool worksWithOwnLua() {
#if LUA_VERSION_NUM == 503
  const std::string_view releases[] = {"5.3.4", "5.3.5", "5.3.6"};
#elif LUA_VERSION_NUM == 504
  const std::string_view releases[] = {"5.4.5", "5.4.6", "5.4.7", "5.4.8"};
#elif LUA_VERSION_NUM == 505
  const std::string_view releases[] = {"5.5.0"};
#else
  // Tables of earlier versions refer to a variable of the copy that made them.
  const std::string_view releases[] = {""};
  return false;
#endif
  // LUA_COPYRIGHT, which lua_ident includes.
  bool known = anySection([&](std::string_view text) {
    for (std::string_view release : releases) {
      std::string copyright = "Lua " + std::string(release) + "  Copyright";
      if (text.find(copyright) != text.npos) return true;
    }
    return false;
  });
  // The type that Lua throws when it is compiled as C++.
  return known && !anySection([](std::string_view text) {
    return text.find("lua_longjmp@@") != text.npos;
  });
}

// The DLL beside this module, for a program with Lua built in.
HMODULE loadOwnLua() {
  if (!worksWithOwnLua()) return NULL;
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

bool luaz3::hasLua() {
  return findLua() != NULL;
}

// For rock/z3.lua, before it requires this module: returns its argument if
// there is a Lua to use, else nothing. Without one it cannot call any function
// of Lua, not even to raise an error.
extern "C" __declspec(dllexport) int luaz3_find_lua(lua_State*) {
  return luaz3::hasLua() ? 1 : 0;
}

#endif  // LUA_Z3_LUA_DLL
