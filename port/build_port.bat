@echo off
rem Builds the literal-port test programs into port\build\ :
rem   port64_<test>.exe  64-bit, the ported code        orig32_<test>.exe  32-bit, runs the ORIGINAL game code in place
rem Then tests\run_diff.bat compares their transcripts. The test list is in tests\tests.txt (one name per line).
setlocal
cd /d "%~dp0"
if "%SC2_TC%"=="" set "SC2_TC=%~dp0..\..\toolchain\llvm-mingw-20261117-ucrt-x86_64\bin"
set "CXX64=%SC2_TC%\x86_64-w64-mingw32-clang++.exe"
set "CXX32=%SC2_TC%\i686-w64-mingw32-clang++.exe"
if not exist build mkdir build
set "FLAGS=-std=c++17 -O1 -Wall -Wextra -static"

if "%SC2_LUA51%"=="" set "SC2_LUA51=%~dp0..\third_party\lua51"
call build_zlib.bat || exit /b 1
call build_lua.bat || exit /b 1

rem the ported code, compiled once into a library (a test links only the parts it uses)
rem The object list exceeds cmd.exe's 8191-character limit. Give llvm-ar
rem a fresh response file with one quoted path per successful compilation.
type nul > build\port-objects.rsp || exit /b 1
for %%S in (src\moho\*.cpp src\gpg\*.cpp src\plat\*.cpp) do (
  "%CXX64%" %FLAGS% -fms-extensions -Iinclude -I../third_party/pl_mpeg -I"%SC2_LUA51%" -c -o "build\%%~nS.o" "%%S" || exit /b 1
  >> build\port-objects.rsp echo "build/%%~nS.o"
)
if exist build\libport.a del build\libport.a
"%SC2_TC%\llvm-ar.exe" rcs build\libport.a @build/port-objects.rsp || exit /b 1
rem Keep the small test runner below the game's fixed 0x400000 image base.
"%CXX32%" %FLAGS% -c -o build\orig32_loader.o tests\orig32\loader.cpp || exit /b 1
set "O32=-Wl,--image-base,0x100000 -Wl,--disable-dynamicbase build\orig32_loader.o"

rem Some native fixtures also exercise private engine headers directly.
rem Resolve the game-specific number conversions after Lua for static linkers.
for /f "usebackq eol=# tokens=1" %%T in ("tests\tests.txt") do (
  "%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_%%T.exe tests\port_%%T.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
  "%CXX32%" %FLAGS% %O32% tests\orig32\orig_%%T.cpp -lgdi32 -luser32 -o build\orig32_%%T.exe || exit /b 1
)
"%CXX64%" %FLAGS% -I"%SC2_LUA51%" -o build\check_lua.exe tests\check_lua.cpp build\liblua51.a build\libport.a || exit /b 1
rem The stock input integration test runs against the native simulation only.
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockinput.exe tests\port_stockinput.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
rem Run tests/check_terrainframe.py with --render for the optional offscreen hardware check.
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_terrainframe.exe tests\port_terrainframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
rem Uses a private stock skirmish, player input and hidden graphics device.
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockframe.exe tests\port_stockframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_deathframe.exe tests\port_deathframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_orderframe.exe tests\port_orderframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockplay.exe tests\port_stockplay.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockcheckpoint.exe tests\port_stockcheckpoint.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_u01archive.exe tests\port_u01archive.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockmissions.exe tests\port_stockmissions.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -o build\port64_stockaudiobank.exe tests\port_stockaudiobank.cpp build\libport.a || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockaudio.exe tests\port_stockaudio.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -o build\port64_audioproject.exe tests\port_audioproject.cpp build\libport.a || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -o build\port64_audioout.exe tests\port_audioout.cpp build\libport.a || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockfrontend.exe tests\port_stockfrontend.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockoptions.exe tests\port_stockoptions.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_pauseoptions.exe tests\port_pauseoptions.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockplayerhud.exe tests\port_stockplayerhud.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockpauseframes.exe tests\port_stockpauseframes.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockpausesound.exe tests\port_stockpausesound.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stocklocalfiles.exe tests\port_stocklocalfiles.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_skirmishprobe.exe tests\port_skirmishprobe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_pcopening.exe tests\port_pcopening.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockfocus.exe tests\port_stockfocus.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_pcsave.exe tests\port_pcsave.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockfilemenus.exe tests\port_stockfilemenus.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockresults.exe tests\port_stockresults.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockdisplaysettings.exe tests\port_stockdisplaysettings.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockstrategicscene.exe tests\port_stockstrategicscene.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockhudtooltip.exe tests\port_stockhudtooltip.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockhoverboxes.exe tests\port_stockhoverboxes.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockgamecommand.exe tests\port_stockgamecommand.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockmovie.exe tests\port_stockmovie.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_usmaudio.exe tests\port_usmaudio.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockreplay.exe tests\port_stockreplay.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_pcreplay.exe tests\port_pcreplay.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stocktutorial.exe tests\port_stocktutorial.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockcampaign.exe tests\port_stockcampaign.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockobjective.exe tests\port_stockobjective.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockscoreboard.exe tests\port_stockscoreboard.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockingamechat.exe tests\port_stockingamechat.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockstretchcursor.exe tests\port_stockstretchcursor.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockoffbase.exe tests\port_stockoffbase.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockstrike.exe tests\port_stockstrike.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stocktitans.exe tests\port_stocktitans.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockfamily.exe tests\port_stockfamily.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockalliance.exe tests\port_stockalliance.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockdelta.exe tests\port_stockdelta.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockoperations.exe tests\port_stockoperations.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stocksplash.exe tests\port_stocksplash.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockunittext.exe tests\port_stockunittext.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockmauilayers.exe tests\port_stockmauilayers.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockping.exe tests\port_stockping.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockranges.exe tests\port_stockranges.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockstrategicplay.exe tests\port_stockstrategicplay.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stocksummary.exe tests\port_stocksummary.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_scoreview.exe tests\port_scoreview.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockreplayparty.exe tests\port_stockreplayparty.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockloadedresults.exe tests\port_stockloadedresults.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockskirmishresults.exe tests\port_stockskirmishresults.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -iquote src/moho -I"%SC2_LUA51%" -o build\port64_stockresultnotice.exe tests\port_stockresultnotice.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockpeer.exe tests\port_stockpeer.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockloop.exe tests\port_stockloop.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 -lws2_32 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stocklegs.exe tests\port_stocklegs.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockreplayhud.exe tests\port_stockreplayhud.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockplacement.exe tests\port_stockplacement.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_groundframe.exe tests\port_groundframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_atlasframe.exe tests\port_atlasframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_effectframe.exe tests\port_effectframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockvision.exe tests\port_stockvision.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockmini.exe tests\port_stockmini.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_postframe.exe tests\port_postframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_resultview.exe tests\port_resultview.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockresult.exe tests\port_stockresult.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockslots.exe tests\port_stockslots.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_hoverview.exe tests\port_hoverview.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_playsave.exe tests\port_playsave.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_waterframe.exe tests\port_waterframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_skyframe.exe tests\port_skyframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockanim.exe tests\port_stockanim.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stocksetup.exe tests\port_stocksetup.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_lightframe.exe tests\port_lightframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_shadowframe.exe tests\port_shadowframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockpanel.exe tests\port_stockpanel.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stocktray.exe tests\port_stocktray.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockresearch.exe tests\port_stockresearch.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockability.exe tests\port_stockability.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_propframe.exe tests\port_propframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_stockcursor.exe tests\port_stockcursor.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_selectionframe.exe tests\port_selectionframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_iconframe.exe tests\port_iconframe.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
"%CXX64%" %FLAGS% -Iinclude -I"%SC2_LUA51%" -o build\port64_savedview.exe tests\port_savedview.cpp build\libport.a build\liblua51.a build\libport.a build\libz.dll.a -lxinput1_3 -lgdi32 -luser32 -ld3d9 -ld3dx9_42 || exit /b 1
echo port build ok
