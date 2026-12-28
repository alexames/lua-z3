-- Tests of what must hold on every version of Lua, from 5.1 to 5.5 and LuaJIT:
-- errors, numbers, and the order in which Lua frees objects.
-- Only declares the suites; run_tests.lua runs them.

local unit = require 'llx.unit'
local z3 = require 'z3'

_ENV = unit.create_test_env(_ENV)

-- An error in Lua has a message. An exception that leaves the module would end
-- the process instead.
local function expect_error(pattern, f, ...)
  local ok, message = pcall(f, ...)
  expect(ok).to.be_falsy()
  expect(tostring(message):find(pattern) ~= nil).to.be_truthy()
end

local function collect()
  collectgarbage()
  collectgarbage()
end

describe('z3 errors', function()
  it('should raise an error when Z3 does', function()
    local ctx = z3.Context()
    local solver = z3.Solver(ctx)
    local x = ctx:int_const('x')
    expect_error('z3 error', function() return x:land(ctx:int_const('y')) end)
    expect_error('z3 error', solver.add, solver, x)
    local p = ctx:bool_const('p')
    expect_error('z3 error', function() return p + p end)
    expect_error('z3 error', function() return -p end)
    expect_error('z3 error', p.lt, p, x)
    expect_error('z3 error', z3.Sum, p, p, x)
    expect_error('z3 error', z3.And, x, p, p)
    expect_error('z3 error', z3.Not, x)
    expect_error('z3 error', z3.Implies, x, p)
    expect_error('z3 error', z3.Ite, x, p, p)
    expect_error('z3 error', x.bvand, x, x)
    expect_error('z3 error', x.bvnot, x)
    expect_error('z3 error', solver.pop, solver)
    expect_error('z3 error', ctx.real_val, ctx, 'abc')
    expect_error('z3 error', ctx.bv_const, ctx, 'b', 0)
    local bits = ctx:bv_const('b', 8)
    expect_error('z3 error', bits.extract, bits, 9, 0)
    solver:add(ctx:bool_val(false))
    expect(solver:check()).to.be_equal_to('unsat')
    expect_error('z3 error', solver.get_model, solver)
  end)

  it('should be usable after an error', function()
    local ctx = z3.Context()
    local solver = z3.Solver(ctx)
    expect_error('z3 error', solver.pop, solver, 3)
    solver:add(ctx:int_const('x'):eq(ctx:int_val(3)))
    expect(solver:check()).to.be_equal_to('sat')
  end)

  it('should raise errors in a coroutine', function()
    local ctx = z3.Context()
    local solver = z3.Solver(ctx)
    local result
    coroutine.wrap(function()
      expect_error('z3 error', solver.pop, solver)
      result = solver:check()
    end)()
    expect(result).to.be_equal_to('sat')
  end)

  it('should reject expressions of another context', function()
    local a, b = z3.Context(), z3.Context()
    local x, y = a:int_const('x'), b:int_const('y')
    local p, q = a:bool_const('p'), b:bool_const('q')
    local solver = z3.Solver(a)
    expect(solver:check()).to.be_equal_to('sat')
    local model = solver:get_model()
    expect_error('different z3.context', function() return x + y end)
    expect_error('different z3.context', x.eq, x, y)
    expect_error('different z3.context', x.substitute, x, x, y)
    expect_error('different z3.context', p.ite, p, x, y)
    expect_error('different z3.context', solver.add, solver, q)
    expect_error('different z3.context', model.eval, model, y)
    expect_error('different z3.context', model.get_value, model, y)
    for _, name in ipairs{'And', 'Or', 'Implies', 'Distinct'} do
      expect_error('different z3.context', z3[name], p, q)
    end
    expect_error('different z3.context', z3.Ite, p, x, y)
    expect_error('different z3.context', z3.Sum, x, y)
  end)

  it('should reject sizes and positions out of range', function()
    local ctx = z3.Context()
    local solver = z3.Solver(ctx)
    expect_error('out of range', ctx.bv_const, ctx, 'b', -1)
    expect_error('out of range', ctx.bv_sort, ctx, 2 ^ 40)
    expect_error('out of range', solver.pop, solver, -1)
    solver:add(ctx:bool_const('b'))
    solver:check()
    local model = solver:get_model()
    expect(model:get_const_decl(1).name).to.be_equal_to('b')
    expect_error('out of range', model.get_const_decl, model, 0)
    expect_error('out of range', model.get_const_decl, model, 2)
  end)
end)

describe('z3 numbers', function()
  it('should take the same integers on every version of Lua', function()
    local ctx = z3.Context()
    local x = ctx:int_const('x')
    expect(tostring(ctx:int_val(3000000000))).to.be_equal_to('3000000000')
    expect(tostring(x + 3000000000)).to.be_equal_to('(+ x 3000000000)')
    expect_error('no integer', ctx.int_val, ctx, 1.5)
    expect_error('no integer', ctx.bv_val, ctx, 1.5, 8)
    expect_error('no integer', function() return x + 0.5 end)
    expect_error('no integer', ctx.int_val, ctx, 1e300)
    expect_error('no integer', ctx.int_val, ctx, 0 / 0)
  end)

  it('should take fractions as reals', function()
    local ctx = z3.Context()
    local r = ctx:real_const('r')
    expect(tostring(ctx:real_val(0.5))).to.be_equal_to('(/ 1.0 2.0)')
    expect(tostring(ctx:real_val(0.1))).to.be_equal_to('(/ 1.0 10.0)')
    expect(tostring(ctx:real_val(3))).to.be_equal_to('3.0')
    expect(tostring(ctx:real_val(3, 4))).to.be_equal_to('(/ 3.0 4.0)')
    expect(tostring(ctx:real_val(-3, 4)))
      .to.be_equal_to(tostring(ctx:real_val(3, -4)))
    expect(tostring(ctx:real_val(-3, -4))).to.be_equal_to('(/ 3.0 4.0)')
    expect(tostring(ctx:real_val(0, -4))).to.be_equal_to('0.0')
    expect(tostring(ctx:real_val('3.25'))).to.be_equal_to('(/ 13.0 4.0)')
    expect(tostring(ctx:real_val(3000000000))).to.be_equal_to('3000000000.0')
    expect(tostring(ctx:real_val(1e20)))
      .to.be_equal_to('100000000000000000000.0')
    expect(tostring(ctx:real_val(1e-7))).to.be_equal_to('(/ 1.0 10000000.0)')
    expect(tostring(r * 0.5)).to.be_equal_to('(* r (/ 1.0 2.0))')
    expect_error('zero', ctx.real_val, ctx, 1, 0)
    expect_error('finite', ctx.real_val, ctx, 1 / 0)
    expect_error('finite', ctx.real_val, ctx, 0 / 0)
  end)

  it('should take a number on either side of an operator', function()
    local ctx = z3.Context()
    local x = ctx:int_const('x')
    expect(tostring(5 + x)).to.be_equal_to('(+ 5 x)')
    expect(tostring(10 - x)).to.be_equal_to('(- 10 x)')
    expect(tostring(x % 3)).to.be_equal_to('(mod x 3)')
    expect(tostring(x:gt(0))).to.be_equal_to('(> x 0)')
    expect(tostring(ctx:bv_const('b', 8):bvand(15)))
      .to.be_equal_to('(bvand b #x0f)')
    expect_error('expected, got number', ctx:bool_const('p').land,
      ctx:bool_const('p'), 1)
  end)

  it('should return integers that Lua can hold, and others as text', function()
    local ctx = z3.Context()
    local solver = z3.Solver(ctx)
    local x, y = ctx:int_const('x'), ctx:int_const('y')
    solver:add(x:eq(ctx:int_val(2 ^ 52)))
    -- 2 ^ 80 + 1, which no Lua number can be
    solver:add(y:eq((x * x) / (2 ^ 24) + 1))
    expect(solver:check()).to.be_equal_to('sat')
    local model = solver:get_model()
    expect(model:get_value(x)).to.be_equal_to(2 ^ 52)
    expect(model:get_value(y)).to.be_equal_to('1208925819614629174706177')
    -- 2 ^ 55 + 1, which only Lua 5.3 and later can hold
    expect(string.format('%s', model:get_value(x * 8 + 1)))
      .to.be_equal_to('36028797018963969')
  end)
end)

describe('z3 strings', function()
  it('should keep what follows a zero byte', function()
    local text = tostring(z3.Context():string_val('a\0b'))
    expect(text:find('b') ~= nil).to.be_truthy()
  end)
end)

describe('z3 memory', function()
  it('should keep a context for as long as its objects', function()
    local solver = z3.Solver(z3.Context())
    local x = z3.Context():int_const('x')
    collect()
    for i = 1, 40 do z3.Context():int_const('y' .. i) end
    collect()
    expect(solver:check()).to.be_equal_to('sat')
    expect(tostring(x + x)).to.be_equal_to('(+ x x)')
  end)

  it('should free the objects that nothing refers to', function()
    local ctx = z3.Context()
    local live = setmetatable({}, {__mode = 'k'})
    for i = 1, 500 do live[ctx:int_val(i)] = true end
    collect()
    local count = 0
    for _ in pairs(live) do count = count + 1 end
    expect(count < 5).to.be_truthy()
    expect(tostring(ctx:int_val(7))).to.be_equal_to('7')
  end)
end)

describe('the solver', function()
  -- Z3 4.15.4 corrupts the heap here, in about one run of four on Windows:
  -- https://github.com/alexames/lua-z3/issues/9
  it('should not corrupt memory in integer problems', function()
    for _ = 1, 20 do
      local ctx = z3.Context()
      local solver = z3.Solver(ctx)
      local d, sum = {}, ctx:int_val(0)
      for i = 1, 12 do
        d[i] = ctx:int_const('d' .. i)
        solver:add(d[i]:gt(0))
      end
      for i = 1, 12 do
        solver:add(z3.Or(d[i]:eq(333), d[i]:eq(667), d[i]:eq(1000)))
        sum = sum + d[i]
      end
      solver:add(sum:eq(6000))
      for i = 1, 12 do
        local m = ctx:int_const('m' .. i)
        local multiple = z3.And(d[i]:eq(125 * m), m:ge(1))
        solver:push()
        solver:add(multiple)
        local result = solver:check()
        solver:pop()
        expect(result ~= 'unknown').to.be_truthy()
        if result == 'sat' then solver:add(multiple) end
      end
    end
  end)
end)

describe('the z3 module', function()
  it('should define no globals', function()
    for _, name in ipairs{'context', 'solver', 'expr', 'sort', 'model'} do
      expect(rawget(_G, 'z3.' .. name)).to.be_nil()
    end
  end)

  it('should count the sorts of a model', function()
    local solver = z3.Solver(z3.Context())
    solver:check()
    expect(solver:get_model():num_sorts()).to.be_equal_to(0)
  end)
end)
