@echo off
rem ------------------------------------------------------------
rem  MP3D: compila, graba en el ESP32 y abre el monitor serie.
rem  Uso: doble clic en este archivo (o "grabar" desde una terminal).
rem ------------------------------------------------------------

rem Trabajar en la carpeta donde esta este archivo (firmware\)
cd /d "%~dp0"

rem Buscar pio: primero en el PATH, si no en la instalacion de PlatformIO
set "PIO=pio"
where pio >nul 2>nul || set "PIO=%USERPROFILE%\.platformio\penv\Scripts\pio.exe"

echo.
echo === Compilando y grabando ===
echo (si falla al conectar: manten BOOT, pulsa RST, suelta BOOT y vuelve a lanzarlo)
echo.
"%PIO%" run -t upload
if errorlevel 1 goto error

echo.
echo === Monitor serie (Ctrl+C para salir) ===
"%PIO%" device monitor
goto fin

:error
echo.
echo *** Algo ha fallado: mira los mensajes de arriba ***

:fin
pause
