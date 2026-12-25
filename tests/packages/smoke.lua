-- Needs nothing but an installed lua-z3, so it also runs embedded in a program.
local z3 = require 'z3'

local ctx = z3.Context()
local solver = z3.Solver(ctx)
local x, y = ctx:int_const('x'), ctx:int_const('y')
solver:add(x:gt(y))
solver:add(y:gt(ctx:int_val(3)))
solver:add(x:lt(ctx:int_val(6)))
assert(solver:check() == 'sat')
local model = solver:get_model()
assert(tostring(model:eval(x)) == '5' and tostring(model:eval(y)) == '4')
solver:add(x:lt(y))
assert(solver:check() == 'unsat')

-- Errors cross from C++ to Lua.
local ok, message = pcall(function() return x + ctx:bool_const('b') end)
assert(not ok and type(message) == 'string', message)
assert(not pcall(z3.Solver, 1))

ctx, solver, x, y, model = nil, nil, nil, nil, nil
collectgarbage()
collectgarbage()
print((jit and jit.version or _VERSION) .. ': z3 works')
