#!/bin/bash
# Installs the rock with LuaRocks on a stock Lua, and runs the tests with it.
# Usage: test_rock.sh <5.1.5|5.2.4|5.3.6|5.4.8|5.5.0|luajit> [<rock> [<server>]]
# With a <rock>, such as "lua-z3 0.1.3", installs that instead of this checkout.
# Needs a C++20 compiler, CMake, git, curl, unzip and libz3-dev.
set -euo pipefail
version=$1 rock=${2:-}
server=${3:-https://alexames.github.io/luarocks-repository}
luarocks=3.13.0
root=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
prefix=$work/prefix interpreter=lua
cd "$work"

if [ "$version" = luajit ]; then
  git clone --quiet --depth 1 --branch v2.1 https://github.com/LuaJIT/LuaJIT.git lua
  make --silent -C lua -j4 PREFIX="$prefix" > lua.log 2>&1 || { tail lua.log; exit 1; }
  make --silent -C lua install PREFIX="$prefix" > lua.log 2>&1
  interpreter=luajit
  [ -e "$prefix/bin/luajit" ] || ln -s "$(basename "$prefix"/bin/luajit-*)" "$prefix/bin/luajit"
else
  mkdir lua
  curl --fail --silent --show-error --location --retry 3 \
    "https://www.lua.org/ftp/lua-$version.tar.gz" | tar -xz --strip-components=1 -C lua
  # As "make linux" does, without readline.
  make --silent -C lua/src all -j4 \
    MYCFLAGS="-DLUA_USE_POSIX -DLUA_USE_DLOPEN" MYLIBS="-Wl,-E -ldl" \
    > lua.log 2>&1 || { tail lua.log; exit 1; }
  make --silent -C lua install INSTALL_TOP="$prefix" > lua.log 2>&1
fi

mkdir luarocks
curl --fail --silent --show-error --location --retry 3 \
  "https://luarocks.github.io/luarocks/releases/luarocks-$luarocks.tar.gz" \
  | tar -xz --strip-components=1 -C luarocks
(cd luarocks
 ./configure --prefix="$prefix" --with-lua="$prefix" \
   --with-lua-interpreter="$interpreter" && make && make install) \
  > luarocks.log 2>&1 || { tail luarocks.log; exit 1; }
export PATH="$prefix/bin:$PATH"
unset LUA_PATH LUA_CPATH LUA_INIT
export HOME=$work  # Leaves out the rocks of the user.
"$interpreter" -v

rocks() {
  "$prefix/bin/luarocks" "$@" > rock.log 2>&1 || { tail -n 40 rock.log; exit 1; }
}
if [ -n "$rock" ]; then
  # shellcheck disable=SC2086  # The name and the version are two arguments.
  rocks install --server="$server" $rock
else
  cp -r "$root" checkout
  rm -rf checkout/build.rock
  (cd checkout && rocks make lua-z3-scm-1.rockspec)
  rm -rf checkout
fi
"$prefix/bin/luarocks" show --porcelain lua-z3 | grep -E '^(rock_)?version|^version' || true

eval "$("$prefix/bin/luarocks" path)"
"$interpreter" "$root/tests/packages/smoke.lua"
rocks install --server="$server" llx
# From a copy without the sources, which must not hide a missing file.
cp -r "$root/tests" "$root/run_tests.lua" "$work"
mkdir -p rock
cp "$root/rock/z3.lua" rock  # test_z3_loader.lua tests this file itself.
"$interpreter" run_tests.lua > tests.log 2>&1 || { tail -n 40 tests.log; exit 1; }
grep -a 'Tests:' tests.log
