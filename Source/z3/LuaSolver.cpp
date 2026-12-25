#include "z3/LuaSolver.hpp"

#include "z3/Binding.hpp"
#include <sstream>

static z3::solver* checkSolver(lua_State* L, int index) {
  return luaW_check<z3::solver>(L, index);
}

// Add an assertion to the solver
static int Solver_add(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  auto* expr = luaz3::checkExpr(L, 2, solver->ctx());
  solver->add(*expr);
  return 0;
}

// Check satisfiability
static int Solver_check(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  z3::check_result result = solver->check();
  switch (result) {
    case z3::sat:
      lua_pushstring(L, "sat");
      break;
    case z3::unsat:
      lua_pushstring(L, "unsat");
      break;
    case z3::unknown:
      lua_pushstring(L, "unknown");
      break;
  }
  return 1;
}

// Get the model (only valid after check() returns sat)
static int Solver_get_model(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  return luaz3::push<z3::model>(L, solver->get_model());
}

// Reset the solver
static int Solver_reset(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  solver->reset();
  return 0;
}

// Push a context (for incremental solving)
static int Solver_push(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  solver->push();
  return 0;
}

// Pop a context
static int Solver_pop(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  unsigned n = lua_isnoneornil(L, 2) ? 1 : luaz3::checkUnsigned(L, 2);
  solver->pop(n);
  return 0;
}

// Get assertions
static int Solver_assertions(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  z3::expr_vector assertions = solver->assertions();
  lua_newtable(L);
  for (unsigned i = 0; i < assertions.size(); ++i) {
    luaz3::push<z3::expr>(L, assertions[i]);
    lua_rawseti(L, -2, i + 1);
  }
  return 1;
}

// Get reason unknown (when check returns unknown)
static int Solver_reason_unknown(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  lua_pushstring(L, solver->reason_unknown().c_str());
  return 1;
}

// Get solver statistics
static int Solver_statistics(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  z3::stats stats = solver->statistics();
  std::ostringstream oss;
  oss << stats;
  lua_pushstring(L, oss.str().c_str());
  return 1;
}

// Convert solver to SMT-LIB2 format
static int Solver_to_smt2(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  lua_pushstring(L, solver->to_smt2().c_str());
  return 1;
}

static int Solver_tostring(lua_State* L) {
  auto* solver = checkSolver(L, 1);
  lua_pushstring(L, solver->to_smt2().c_str());
  return 1;
}

static luaL_Reg solverTable[] = {
    {NULL, NULL}
};

static luaL_Reg solverMetatable[] = {
    {"add", luaz3::guarded<Solver_add>},
    {"check", luaz3::guarded<Solver_check>},
    {"get_model", luaz3::guarded<Solver_get_model>},
    {"reset", luaz3::guarded<Solver_reset>},
    {"push", luaz3::guarded<Solver_push>},
    {"pop", luaz3::guarded<Solver_pop>},
    {"assertions", luaz3::guarded<Solver_assertions>},
    {"reason_unknown", luaz3::guarded<Solver_reason_unknown>},
    {"statistics", luaz3::guarded<Solver_statistics>},
    {"to_smt2", luaz3::guarded<Solver_to_smt2>},
    {"__tostring", luaz3::guarded<Solver_tostring>},
    {NULL, NULL}
};

int luaopen_z3_solver(lua_State* L) {
  luaW_setfuncs<z3::solver>(
      L,
      "z3.solver",
      solverTable,
      solverMetatable,
      nullptr,
      luaz3::deallocate<z3::solver>
  );
  return 1;
}
