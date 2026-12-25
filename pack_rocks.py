'''Make a binary rock for Windows from each module in dist/.

Run build_all.bat first. Writes to rocks/, for each version LV of Lua:
  lua-z3-VERSION-LV.win32-x86_64.rock   the module, Z3 included
  lua-z3-VERSION-LV.rockspec            builds from source on other systems

The rockspec has to build, too: LuaRocks takes the highest revision, LV, on
every system, and has no binary rock for the others.

Usage: python pack_rocks.py [51 52 53 54 55]
'''
import hashlib
import pathlib
import re
import sys
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent
ARCH = 'win32-x86_64'


def projectVersion():
  text = (ROOT/'CMakeLists.txt').read_text(encoding='utf-8')
  return re.search(r'^\s*VERSION (\d+\.\d+\.\d+)$', text, re.MULTILINE).group(1)


def replaceOnce(text, old, new):
  if text.count(old) != 1:
    sys.exit(f'error: expected one {old!r} in the rockspec')
  return text.replace(old, new)


def makeRockspec(version, lv):
  major, minor = lv[0], int(lv[1:])
  text = (ROOT/'lua-z3-scm-1.rockspec').read_text(encoding='utf-8')
  text = replaceOnce(text, '"scm-1"', f'"{version}-{lv}"')
  text = replaceOnce(text, 'branch = "main"', f'tag = "v{version}"')
  return replaceOnce(text, '"lua >= 5.1, < 5.6"',
                     f'"lua >= {major}.{minor}, < {major}.{minor + 1}"')


def pack(version, lv):
  dist = ROOT/'dist'/f'lua{lv}'
  module = dist/'z3_native.dll'
  if not module.exists():
    sys.exit(f'error: no {module}: run build_all.bat first')
  lib = {'z3_native.dll': module.read_bytes()}
  # For a program with Lua built in; rock/z3.lua says why not before 5.3.
  if int(lv) >= 53:
    lib[f'lua{lv}.dll'] = (dist/f'lua{lv}.dll').read_bytes()
  lua = {'z3.lua': (ROOT/'rock'/'z3.lua').read_bytes()}
  spec = f'lua-z3-{version}-{lv}.rockspec'
  specText = makeRockspec(version, lv).encode()

  def entries(files):
    return '\n'.join(f'      ["{name}"] = "{hashlib.md5(data).hexdigest()}",'
                     for name, data in files.items())

  manifest = (f'rock_manifest = {{\n   lib = {{\n{entries(lib)}\n   }},\n'
              f'   lua = {{\n{entries(lua)}\n   }},\n'
              f'   ["{spec}"] = "{hashlib.md5(specText).hexdigest()}",\n}}\n')
  rocks = ROOT/'rocks'
  rocks.mkdir(exist_ok=True)
  (rocks/spec).write_bytes(specText)
  rock = rocks/f'lua-z3-{version}-{lv}.{ARCH}.rock'
  with zipfile.ZipFile(rock, 'w', zipfile.ZIP_DEFLATED) as archive:
    for name, data in lib.items():
      archive.writestr(f'lib/{name}', data)
    for name, data in lua.items():
      archive.writestr(f'lua/{name}', data)
    archive.writestr(spec, specText)
    archive.writestr('rock_manifest', manifest)
  print(rock.relative_to(ROOT))


if __name__ == '__main__':
  for lv in sys.argv[1:] or ['51', '52', '53', '54', '55']:
    pack(projectVersion(), lv)
