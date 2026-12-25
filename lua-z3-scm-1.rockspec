rockspec_format = "3.0"
package = "lua-z3"
version = "scm-1"

source = {
   url = "git+https://github.com/alexames/lua-z3.git",
   branch = "main"
}

description = {
   summary = "Lua bindings for the Z3 theorem prover",
   detailed = [[
      lua-z3 provides Lua bindings for the Z3 theorem prover,
      allowing you to use Z3's powerful SMT solving capabilities
      directly from Lua code.
   ]],
   homepage = "https://github.com/alexames/lua-z3",
   license = "MIT"
}

dependencies = {
   "lua >= 5.1, < 5.6"
}

-- On Windows there are binary rocks with Z3 in them. Elsewhere this builds the
-- module, which needs CMake, a C++20 compiler and Z3 with its headers, such as
-- Debian's libz3-dev.
external_dependencies = {
   platforms = {
      unix = {
         Z3 = {
            header = "z3++.h",
            library = "z3"
         }
      }
   }
}

build = {
   type = "command",
   build_command = 'cmake -S packaging -B build.rock -DCMAKE_BUILD_TYPE=Release -DLUA_Z3_ROCK=ON "-DLUA_INCDIR=$(LUA_INCDIR)" "-DLUA_LIBDIR=$(LUA_LIBDIR)" "-DLUALIB=$(LUALIB)" "-DLUADIR=$(LUADIR)" "-DLIBDIR=$(LIBDIR)" "-DZ3_INCDIR=$(Z3_INCDIR)" "-DZ3_LIBDIR=$(Z3_LIBDIR)" && cmake --build build.rock --config Release',
   install_command = "cmake --install build.rock --config Release"
}
