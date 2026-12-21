@echo off
setlocal
cd /d "%~dp0"
if "%SC2_TC%"=="" set "SC2_TC=%~dp0..\..\toolchain\llvm-mingw-20261117-ucrt-x86_64\bin"
if not exist build mkdir build
if "%SC2_ZLIB%"=="" set "SC2_ZLIB=%~dp0..\..\tools\mingit\ucrt64\bin\zlib1.dll"
if not exist "%SC2_ZLIB%" (
  echo Set SC2_ZLIB to the path of an x64 zlib1.dll.
  exit /b 1
)
copy /y /b "%SC2_ZLIB%" build\zlib1.dll >nul || exit /b 1
"%SC2_TC%\x86_64-w64-mingw32-dlltool.exe" -d src\plat\zlib1.def -l build\libz.dll.a || exit /b 1
