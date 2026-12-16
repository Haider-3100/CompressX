@echo off
rem Builds build\compressx_gui.exe with g++ (MSYS2). Double-click it, or run it
rem from any folder. The first build takes a while because of ImGui. After
rem that, ImGui is only built again if build\imgui is deleted.
setlocal enabledelayedexpansion
cd /d "%~dp0"

where g++ >nul 2>nul
if errorlevel 1 set "PATH=C:\msys64\ucrt64\bin;%PATH%"
where g++ >nul 2>nul
if errorlevel 1 (
    echo g++ was not found. Install MSYS2 with the ucrt64 gcc package first.
    goto failed
)

set IMGUI=third_party\imgui
if not exist build\imgui mkdir build\imgui
set OBJECTS=
for %%f in (%IMGUI%\*.cpp) do (
    if not exist build\imgui\%%~nf.o (
        echo Building %%~nxf
        g++ -std=c++17 -O2 -I%IMGUI% -c %%f -o build\imgui\%%~nf.o || goto failed
    )
    set OBJECTS=!OBJECTS! build\imgui\%%~nf.o
)

rem The manifest makes Windows give us file names in UTF-8
windres -I windows windows\compressx.rc -o build\compressx_rc.o || goto failed

set SOURCES=
for %%f in (gui\*.cpp src\*.cpp) do set SOURCES=!SOURCES! %%f

echo Building CompressX
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude -Igui -I%IMGUI% !SOURCES! !OBJECTS! build\compressx_rc.o -o build\compressx_gui.exe -static -mwindows -lopengl32 -lgdi32 -ldwmapi -limm32 -lole32 -luuid -lshell32 || goto failed

echo Done: %cd%\build\compressx_gui.exe
exit /b 0

:failed
echo The build FAILED, see the messages above.
echo If it says "Permission denied", close the CompressX window and try again.
pause
exit /b 1
