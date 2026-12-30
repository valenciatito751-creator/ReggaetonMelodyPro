@echo off
cd /d "%~dp0"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || goto error
cmake --build build --config Release --parallel || goto error
ctest --test-dir build -C Release --output-on-failure || goto error
echo.
echo LISTO. Programa: build\RMP_artefacts\Release\Standalone
echo Plugins VST3:  build\RMP_artefacts\Release\VST3  y  build\RMPFX_artefacts\Release\VST3
pause
exit /b 0
:error
echo.
echo ERROR: copia el texto de arriba y enviamelo.
pause
exit /b 1
