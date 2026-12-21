@echo off
setlocal
cd /d "%~dp0"
if "%SC2_TC%"=="" set "SC2_TC=%~dp0..\..\toolchain\llvm-mingw-20261117-ucrt-x86_64\bin"
if "%SC2_LUA51%"=="" set "SC2_LUA51=%~dp0..\third_party\lua51"
if not exist "%SC2_LUA51%\lua.h" (
  echo Missing the SC2 Lua 5.1 sources at "%SC2_LUA51%".
  exit /b 1
)
if not exist build\lua mkdir build\lua
set "LUAOBJS="
rem Engine runtime only. Exclude the standalone interpreter, compiler and listing program.
for %%S in (lapi lauxlib lbaselib lcode ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lundump lvm lzio) do (
  "%SC2_TC%\x86_64-w64-mingw32-clang.exe" -std=c99 -O2 -Wno-empty-body -ffp-contract=off -DSC2_GAME_NUMBERS -Iinclude -c "%SC2_LUA51%\%%S.c" -o build\lua\%%S.o || exit /b 1
  call set "LUAOBJS=%%LUAOBJS%% build\lua\%%S.o"
)
"%SC2_TC%\llvm-ar.exe" rcs build\liblua51.a %LUAOBJS% || exit /b 1
