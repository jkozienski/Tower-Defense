@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "config=Release"
if /I "%~1"=="Debug" set "config=Debug"
if not "%~1"=="" if /I not "%~1"=="%config%" goto usage
if not "%~2"=="" goto usage
if not defined CMAKE_BUILD_PARALLEL_LEVEL set "CMAKE_BUILD_PARALLEL_LEVEL=8"
cmake -S . -B "build/%config%" -G Ninja -DCMAKE_BUILD_TYPE=%config% || exit /b 1
cmake --build "build/%config%" || exit /b 1
exit /b 0

:usage
echo Usage: build.cmd [Debug^|Release]
exit /b 2
