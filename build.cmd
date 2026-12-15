@echo off
setlocal
cd /d "%~dp0"
set "src=%CD%\build\SFML-2.6.1"
if exist "%src%\.ready" goto configure
if not exist build mkdir build
if not exist build\sfml.zip curl.exe -fsSL https://codeload.github.com/SFML/SFML/zip/refs/tags/2.6.1 -o build\sfml.zip || exit /b 1
powershell.exe -NoProfile -Command "if ((Get-FileHash build\sfml.zip).Hash -ne 'D7C4C524B4224DBC31F802A270F62503A3C37540897DE06290D856A74D6FAF7C') { throw 'Invalid build/sfml.zip' }" || exit /b 1
tar.exe -xf build\sfml.zip -C build --exclude "*/extlibs/libs-osx" || exit /b 1
echo ready>"%src%\.ready"
:configure
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DFETCHCONTENT_SOURCE_DIR_SFML=%src%" || exit /b 1
cmake --build build --parallel 8 || exit /b 1
