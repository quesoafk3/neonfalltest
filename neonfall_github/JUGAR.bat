@echo off
cd /d "%~dp0"
set "B=C:\msys64\ucrt64"
if not exist "%B%\bin\g++.exe" (
  echo No encuentro el compilador en %B%. Sigue los pasos de LEEME_PC.txt
  pause
  exit /b 1
)
set "PATH=%B%\bin;%PATH%"
echo Compilando...
g++ -std=c++14 -O2 src\main.cpp -o neonfall.exe -lmingw32 -lSDL2main -lSDL2
if errorlevel 1 (
  echo ERROR al compilar. Copia el texto de arriba.
  pause
  exit /b 1
)
neonfall.exe
