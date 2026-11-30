@echo off
title 3D Interactive Vending Machine
cd /d "%~dp0"
set "PATH=C:\msys64\ucrt64\bin;%PATH%"

set "EXE_PATH=build\bin\VendingMachine3D_v3.exe"
if not exist "%EXE_PATH%" set "EXE_PATH=build\bin\VendingMachine3D_v3.exe"
if not exist "%EXE_PATH%" set "EXE_PATH=build\bin\VendingMachine3D_v2.exe"
if not exist "%EXE_PATH%" set "EXE_PATH=build\bin\VendingMachine3D.exe"
if not exist "%EXE_PATH%" set "EXE_PATH=build\VendingMachine3D.exe"

if not exist "%EXE_PATH%" (
    echo [INFO] Dang bien dich du an VendingMachine3D...
    cmake --build build --target VendingMachine3D --parallel
)

echo [INFO] Dang khoi chay 3D Vending Machine...
start "" "%EXE_PATH%"
