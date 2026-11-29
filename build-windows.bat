@echo off
cd /d "%~dp0"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build build --config Release --target TubeScreamer_VST3 || exit /b 1
explorer "%~dp0build\TubeScreamer_artefacts\Release\VST3"
