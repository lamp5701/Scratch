@echo off
echo ============================================
echo  Compilando Scratch (VST3)
echo  By: M32 Producciones
echo ============================================

cmake -B build
if %errorlevel% neq 0 (
    echo Error configurando CMake. Asegurate de tener Visual Studio y CMake instalados.
    pause
    exit /b 1
)

cmake --build build --config Release --target Scratch_VST3
if %errorlevel% neq 0 (
    echo Error al compilar el plugin VST3.
    pause
    exit /b 1
)

echo.
echo Listo! El archivo VST3 se genero en:
echo build\Scratch_artefacts\Release\VST3\Scratch.vst3
echo Copia esa carpeta a: C:\Program Files\Common Files\VST3\
pause
