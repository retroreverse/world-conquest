@echo off
rem Top-level native DOS/Windows build script for world-conquest
rem Usage:
rem   BUILD.BAT        - build all available targets
rem   BUILD.BAT DOS    - build DOS target only
rem   BUILD.BAT NT     - build Windows NT target only
rem   BUILD.BAT UTILS  - build support utilities only

set TARGET=%1
if "%TARGET%"=="" set TARGET=ALL

if /i "%TARGET%"=="ALL" call dos_build.bat
if /i "%TARGET%"=="DOS" call dos_build.bat

:end
echo Done.
