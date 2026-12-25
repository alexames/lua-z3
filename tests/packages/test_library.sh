#!/bin/bash
# Installs the library that the vcpkg port installs, and builds a program that
# embeds Lua with it, against the packages of Debian or Ubuntu.
# Usage: test_library.sh <lua51|lua52|lua53|lua54|luajit>
# Needs a C++20 compiler, CMake, git, libz3-dev, and the -dev package of the Lua.
set -euo pipefail
port=$1
root=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

# Those packages have no CMake package, as the ports of vcpkg do.
cmake_package() {  # <name> <target> <library> <include directory>
  mkdir -p "deps/share/$1"
  cat > "deps/share/$1/$1-config.cmake" <<EOF
if(NOT TARGET $2)
  find_library($1_LIBRARY NAMES $3 REQUIRED)
  add_library($2 UNKNOWN IMPORTED)
  set_target_properties($2 PROPERTIES
    IMPORTED_LOCATION "\${$1_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "$4")
endif()
EOF
}
cmake_package z3 z3::libz3 z3 /usr/include
if [ "$port" != luajit ]; then
  dotted=${port:3:1}.${port:4}
  cmake_package "$port" "$port::$port" "lua$dotted" "/usr/include/lua$dotted"
fi
git -c advice.detachedHead=false clone --quiet --depth 1 --branch v0.0.7 \
  https://github.com/alexames/luawrapper.git luawrapper

quietly() { "$@" > log 2>&1 || { tail -n 40 log; exit 1; }; }
quietly cmake -S "$root/packaging" -B library -DLUA_PORT="$port" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$work/deps" \
  -DLUAWRAPPER_INCLUDE_DIR="$work/luawrapper/include" \
  -DCMAKE_INSTALL_PREFIX="$work/installed"
quietly cmake --build library -j4
quietly cmake --install library
quietly cmake -S "$root/tests/packages/embed" -B embed \
  -DCMAKE_PREFIX_PATH="$work/deps;$work/installed"
quietly cmake --build embed
embed/embed "$root/tests/packages/smoke.lua"
