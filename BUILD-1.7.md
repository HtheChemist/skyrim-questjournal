# Building for Skyrim SE/AE 1.7.x

Skyrim 1.7.x (e.g. 1.7.104) ships a new Address Library format. SKSE refuses plugins
built against older CommonLibSSE-NG with *"must be recompiled for new address library"*,
which is what happens with the 1.2.0 DLL on Nexus. The plugin code itself needs no
address changes: CommonLibSSE-NG **13.1.0** resolves the existing SE/AE IDs on 1.7.x.

Changes on this branch:

- `CMakeLists.txt`: optional `QJO_COMMONLIB_ROOT` to build against a CommonLibSSE-NG
  source checkout (the vcpkg registry pinned in `vcpkg-configuration.json` predates 1.7).
  Without it, the original vcpkg build is unchanged.
- `src/QuestMenu.h`: declare `JournalMenuEx`'s destructor. With CommonLibSSE-NG 13.x the
  implicit one is deleted and clang rejects it overriding the virtual base destructor.
  The class is only used for vtable hooks and is never constructed.
- `src/Translation.cpp`: load `Interface/Translations/Quest Journal Overhaul_<LANG>.txt` into
  the game's Scaleform translator at `kDataLoaded`. SKSE 2.3.x only imports translation files
  named after loaded .esp/.esm/.esl files; this mod has none, so the UI showed raw `$KEYS`.
  Existing entries are kept (`insert`), so this is a no-op where SKSE already loaded the file.

## With MSVC (Windows)

```powershell
git clone https://github.com/alandtse/CommonLibSSE-NG.git ../CommonLibSSE-NG
git -C ../CommonLibSSE-NG checkout --detach 12d61f3c39f7d4ba1b1ab543df2bca0e613dc747   # v13.1.0
# vcpkg: spdlog, directxtk, rapidcsv, xbyak, simpleini, nlohmann-json (x64-windows-static-md)
cmake --preset release -DQJO_COMMONLIB_ROOT=../CommonLibSSE-NG
cmake --build build/release
```

## Cross-compiling on macOS/Linux (clang-cl + xwin), as used for the release DLL

Tools: LLVM (`clang-cl`, `lld-link`, `llvm-rc`, `llvm-mt`), CMake, Ninja, [xwin](https://github.com/Jake-Shadle/xwin) 0.10.

```bash
xwin --accept-license --arch x86_64 splat --output ./xwin-out \
     --use-winsysroot-style --preserve-ms-arch-notation

git clone https://github.com/alandtse/CommonLibSSE-NG.git
git -C CommonLibSSE-NG checkout --detach 12d61f3c39f7d4ba1b1ab543df2bca0e613dc747
TC=$PWD/CommonLibSSE-NG/cmake/toolchain-linux-clangcl.cmake

# header-only deps
git clone --depth 1 -b v1.17.0 https://github.com/gabime/spdlog
git clone --depth 1 -b v8.92  https://github.com/d99kris/rapidcsv
git clone --depth 1 -b v7.28  https://github.com/herumi/xbyak
git clone --depth 1 -b v4.22  https://github.com/brofield/simpleini
git clone --depth 1 -b v3.12.0 https://github.com/nlohmann/json
git clone --depth 1 https://github.com/microsoft/DirectXTK

# spdlog must be the compiled library: header-only mode pulls <windows.h> into every TU,
# whose macros (CP_UTF8, HKEY_*, IMAGE_SCN_*) break CommonLib's REX::W32 headers.
cmake -S spdlog -B spdlog/build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE=$TC -DXWIN_SYSROOT=$PWD/xwin-out \
      -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL -DSPDLOG_BUILD_EXAMPLE=OFF \
      -DCMAKE_INSTALL_PREFIX=$PWD/deps-install
cmake --build spdlog/build && cmake --install spdlog/build

cmake -S skyrim-questjournal -B qjo-build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE=$TC -DXWIN_SYSROOT=$PWD/xwin-out \
      -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL \
      -DQJO_COMMONLIB_ROOT=$PWD/CommonLibSSE-NG \
      -Dspdlog_DIR=$PWD/deps-install/lib/cmake/spdlog \
      -Ddirectxtk_DIR=$PWD/skyrim-questjournal/cmake/cross \
      -DDIRECTXTK_INCLUDE_DIR=$PWD/DirectXTK/Inc \
      -DRAPIDCSV_INCLUDE_DIRS=$PWD/rapidcsv/src \
      "-DCMAKE_CXX_FLAGS=-I$PWD/xbyak -I$PWD/simpleini -I$PWD/json/include"
cmake --build qjo-build
# -> qjo-build/QuestJournalOverhaul.dll
```

Tested on Skyrim 1.7.104 with SKSE 2.3.1: loads (`loaded correctly`), reads its quest category
mapping and translations, and the journal works in game (categories, map button). As the CommonLib docs note, a clean clang-cl build proves the toolchain,
not runtime correctness; report in-game issues.
