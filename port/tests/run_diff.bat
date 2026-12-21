@echo off
rem Differential tests of the literal port: every script runs twice, once against the 64-bit port (port64_*.exe)
rem and once against the ORIGINAL game code (orig32_*.exe, see tests\orig32\orig32.h), and the two transcripts
rem must be identical byte for byte. Build first with port\build_port.bat. Tests and case counts: tests\tests.txt.
setlocal
cd /d "%~dp0..\build" || exit /b 1
set "FAILED=0"
for /f "usebackq eol=# tokens=1,2" %%T in ("%~dp0tests.txt") do call :one %%T %%U
if "%FAILED%"=="0" (echo ALL PASS) else (echo %FAILED% FAILED)
exit /b %FAILED%

:one
.\port64_%1.exe %2 > port64_%1.txt 2> port64_%1.err
if not "%errorlevel%"=="0" (echo FAIL %1: the port run exited with an error & set /a FAILED+=1 & exit /b 0)
.\orig32_%1.exe %2 > orig32_%1.txt 2> orig32_%1.err
if not "%errorlevel%"=="0" (echo FAIL %1: the original-code run exited with an error & type orig32_%1.err & set /a FAILED+=1 & exit /b 0)
fc /b port64_%1.txt orig32_%1.txt > nul
if not "%errorlevel%"=="0" (echo FAIL %1: transcripts differ & set /a FAILED+=1 & exit /b 0)
for %%F in (orig32_%1.txt) do echo PASS %1: identical transcripts, %2 cases, %%~zF bytes
exit /b 0
