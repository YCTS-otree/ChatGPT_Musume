@echo off
setlocal
cd /d "%~dp0"
if not exist "Temp\build\Musume.exe" (
    echo Build first with .\build.ps1
    exit /b 1
)
if not defined MUSUME_QT_ROOT set "MUSUME_QT_ROOT=G:\C++\tools\Qt\6.8.3\msvc2022_64"
set "PATH=%MUSUME_QT_ROOT%\bin;%PATH%"
set "QML_DISABLE_DISK_CACHE=1"
if /i "%~1"=="--demo" (
    start "" "Temp\build\Musume.exe" --demo
) else (
    start "" "Temp\build\Musume.exe"
)
