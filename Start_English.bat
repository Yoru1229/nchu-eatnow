@echo off
chcp 65001 >nul
cd /d "%~dp0"

if exist "eatnow.exe" (
    "eatnow.exe" --en
) else if exist "bin\Release\eatnow.exe" (
    "bin\Release\eatnow.exe" --en
) else if exist "bin\Debug\eatnow.exe" (
    "bin\Debug\eatnow.exe" --en
) else (
    echo Please compile the project first.
    pause
)
