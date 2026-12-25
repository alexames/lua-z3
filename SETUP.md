# Releasing lua-z3

1. In a pull request, set the new version in `CMakeLists.txt`,
   `packaging/CMakeLists.txt` and `vcpkg.json`.
2. On Windows, run `build_all.bat`, then `python pack_rocks.py`. Test the rocks
   in `rocks`.
3. Merge, and push a tag, such as `v0.1.3`. The workflows add the source
   rockspec to
   [luarocks-repository](https://github.com/alexames/luarocks-repository), and
   update the port in
   [vcpkg-registry](https://github.com/alexames/vcpkg-registry), which tests it
   first. That takes about 20 minutes, since it builds Z3.
4. Add the binary rocks of that version to `luarocks-repository`: `deploy.bat`
   copies them and updates the manifests, which needs LuaRocks 3.13 or later to
   include Lua 5.5. Commit and push there.

The port lives in `vcpkg-registry` only. A change to its dependencies or build
is a pull request there.

Never write a token in a file. The workflows use the secrets `REPO_ACCESS_TOKEN`
and `VCPKG_REGISTRY_TOKEN`, and `vcpkger.py` reads `GITHUB_TOKEN`.
