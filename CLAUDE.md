# Claude Code Project Instructions

This file contains instructions for Claude Code when working on the lua-z3 project.

## Project Overview

lua-z3 is a binding of the Z3 theorem prover for Lua 5.1 to 5.5 and LuaJIT, written in C++23 using the LuaWrapper library for object bindings.

### Key Architecture Concepts

- **LuaWrapper Bindings**: Uses LuaWrapper to expose Z3 C++ objects to Lua with proper garbage collection
- **Shared Library**: Builds as a shared library (.dll/.so) that can be loaded directly by Lua's `require`
- **vcpkg Integration**: Dependencies managed via vcpkg with custom registry support

### Important Files and Directories

| Path | Purpose |
|------|---------|
| `Source/z3/` | Core binding implementation |
| `Source/z3/Include/z3/` | Public headers |
| `Source/z3/LuaZ3.cpp` | Main module entry point (`luaopen_z3`) |
| `Source/z3/LuaContext.cpp` | z3::context bindings |
| `Source/z3/LuaSolver.cpp` | z3::solver bindings |
| `Source/z3/LuaExpr.cpp` | z3::expr bindings (expressions and formulas) |
| `Source/z3/LuaSort.cpp` | z3::sort bindings (types) |
| `Source/z3/LuaModel.cpp` | z3::model bindings (solutions) |
| `Source/z3/Binding.cpp` | Shared helpers: ownership, errors and argument checks |
| `cmake/` | CMake helper modules, and the vcpkg triplet |
| `packaging/` | The build that LuaRocks and the vcpkg port use |
| `include/lua_z3.h` | The header for C++ programs that embed Lua |
| `rock/z3.lua` | What `require("z3")` loads from the rock |
| `tests/packages/` | Tests of the installed packages |

### CMake Build System

The development build uses [Targets](https://github.com/alexames/targets), whose rules describe a target
in one call:

```cmake
cpp_library(
  TARGET lua_z3
  SHARED
  SOURCES
    PUBLIC z3/Binding.hpp  # below Include
    PRIVATE Binding.cpp
  DEPENDENCIES
    PUBLIC luawrapper::luawrapper z3::libz3
)
```

The binary rocks for Windows come from this build, too (`build_all.bat`, `pack_rocks.py`). `packaging/`
does without Targets, so that LuaRocks and vcpkg need nothing but CMake to build the module.

---

## Git Workflow (IMPORTANT)

### Never Commit Directly to Main

**All changes must go through a feature or bugfix branch.** Do not commit directly to `main`.

### Branch Naming

| Change Type | Branch Prefix | Example |
|-------------|---------------|---------|
| New feature | `feature/` | `feature/array-bindings` |
| Bug fix | `bug/` | `bug/memory-leak-fix` |
| Refactoring | `refactor/` | `refactor/api-cleanup` |
| Documentation | `docs/` | `docs/api-reference` |
| Tests | `test/` | `test/solver-coverage` |

### Workflow Steps

```bash
# 1. Start from main and create a branch
git checkout main
git pull origin main
git checkout -b feature/descriptive-name

# 2. Make small, focused commits
git add <files>
git commit -m "Short description of change"

# 3. When complete, push and create PR
git push -u origin feature/descriptive-name
gh pr create --title "Feature: Description" --body "..."
```

### Commit Guidelines

**Small, focused commits.** Each commit should:
- Represent a single logical change
- Be independently reviewable
- Compile successfully
- Have a descriptive message

**Commit message format:**
```
<short summary>

<optional detailed description>
```

**Do NOT use conventional commit prefixes** like `feat:`, `fix:`, `docs:`, etc.
Just write a clear, descriptive summary starting with a capital letter.

---

## Testing Requirements

Tests should accompany changes whenever possible:

- **New bindings:** Add tests for new Z3 functionality
- **Bug fixes:** Add a test that reproduces the bug
- **API changes:** Update existing tests

### Running Tests

```bash
lua run_tests.lua    # for each version of Lua; see README.md
```

---

## Build Commands

```bash
# Configure
cmake -B Build

# Build
cmake --build Build --config Release

# Run tests
lua run_tests.lua
```

---

## Code Patterns and Conventions

### Adding New Bindings

Follow the existing pattern for new Z3 types:

1. Create header `Source/z3/Include/z3/LuaNewType.hpp`
2. Create implementation `Source/z3/LuaNewType.cpp`
3. Add `luaopen_z3_newtype()` function
4. Register in `LuaZ3.cpp`
5. Add to `CMakeLists.txt` SOURCES

### LuaWrapper Usage Pattern

```cpp
static z3::mytype* checkMyType(lua_State* L, int index) {
  return luaW_check<z3::mytype>(L, index);
}

// Method implementation: check every argument, then create C++ objects
static int MyType_method(lua_State* L) {
  auto* obj = checkMyType(L, 1);
  auto* expr = luaz3::checkExpr(L, 2, obj->ctx());
  return luaz3::push<z3::expr>(L, obj->method(*expr));
}

// Method table: every function is guarded
static luaL_Reg myTypeMetatable[] = {
    {"method", luaz3::guarded<MyType_method>},
    {"__tostring", luaz3::guarded<MyType_tostring>},
    {NULL, NULL}
};

// Registration function: defines no global
int luaopen_z3_mytype(lua_State* L) {
  luaW_setfuncs<z3::mytype>(
      L, "z3.mytype",
      myTypeTable, myTypeMetatable,
      nullptr, luaz3::deallocate<z3::mytype>
  );
  return 1;
}
```

### Memory Management

- `luaz3::push` copies a Z3 object to the heap, and Lua owns the copy
- Each object keeps its context alive (`luaz3::retain`), since Lua may collect
  the context first
- A Lua error may skip destructors, so raise none while a C++ object is alive

### Error Handling

`luaz3::guarded` turns a C++ exception into a Lua error. An exception that
leaves the module ends the process. Never use `catch (...)`: it would catch
LuaJIT's own errors.

### Lua Versions

- Before Lua 5.3 every number is a double, and `luaL_checkinteger` drops a
  fraction. Use `luaz3::checkInteger` and `luaz3::checkUnsigned`.
- The module and the program must share one Lua DLL; see
  `cmake/triplets/x64-windows-lua-module.cmake` and `Source/z3/FindLua.cpp`.

---

## Pre-Submission Checklist

Before pushing a branch:

- [ ] Code compiles without warnings
- [ ] Tests pass
- [ ] Commits are small and focused
- [ ] Commit messages are descriptive
- [ ] Branch is named appropriately (`feature/`, `bug/`, etc.)
- [ ] PR description is complete

---

## Releasing

See `SETUP.md`.

---

## Lua API Overview

### Basic Usage

```lua
local z3 = require("z3")

-- Create a context and solver
local ctx = z3.Context()
local solver = z3.Solver(ctx)

-- Create integer variables
local x = ctx:int_const("x")
local y = ctx:int_const("y")

-- Add constraints
solver:add(x:gt(y))       -- x > y
solver:add(y:gt(ctx:int_val(0)))  -- y > 0
solver:add(x:lt(ctx:int_val(10))) -- x < 10

-- Check satisfiability
if solver:check() == "sat" then
  local model = solver:get_model()
  print("x =", model:get_value(x))
  print("y =", model:get_value(y))
end
```

### Expression Operations

- Arithmetic: `+`, `-`, `*`, `/`, `%`, `^` (via metamethods)
- Comparison: `:eq()`, `:ne()`, `:lt()`, `:le()`, `:gt()`, `:ge()`
- Logical: `:land()`, `:lor()`, `:lnot()`, `:implies()`
- Bitvector: `:bvand()`, `:bvor()`, `:bvxor()`, `:bvnot()`, `:extract()`, `:concat()`

### Module Functions

- `z3.And(...)` - Logical AND of multiple expressions
- `z3.Or(...)` - Logical OR of multiple expressions
- `z3.Not(expr)` - Logical negation
- `z3.Implies(a, b)` - Implication
- `z3.Ite(cond, then, else)` - If-then-else
- `z3.Distinct(...)` - All arguments are distinct
