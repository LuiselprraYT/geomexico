@echo off
gcc main.c -o geomexico.exe -Wall -Wextra -I. -L. -lraylib -lopengl32 -lgdi32 -lwinmm
if %errorlevel% neq 0 (
    echo Error de compilacion.
    exit /b %errorlevel%
)
echo Compilacion exitosa: geomexico.exe
