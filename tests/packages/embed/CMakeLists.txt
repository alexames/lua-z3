# A C++ program with Lua and lua-z3 in it, built against the installed package.
cmake_minimum_required(VERSION 3.21)
project(embed LANGUAGES CXX)

find_package(lua-z3 CONFIG REQUIRED)
add_executable(embed main.cpp)
target_link_libraries(embed PRIVATE lua-z3::lua-z3)
