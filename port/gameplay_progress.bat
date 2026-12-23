@echo off
setlocal EnableExtensions DisableDelayedExpansion
title SC2 offline skirmish gameplay checks
cd /d "%~dp0" || exit /b 1
python -B tools\gameplay_progress.py --watch 30 %*
if errorlevel 1 pause
