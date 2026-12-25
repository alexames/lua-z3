-- Test runner for lua-z3.
-- Usage: lua run_tests.lua (via the project's lua.bat wrapper)

dofile("tests/test_z3_loader.lua")
-- Declares its suites, which the runner at the end of test_z3.lua runs too.
dofile("tests/test_z3_errors.lua")
dofile("tests/test_z3.lua")
