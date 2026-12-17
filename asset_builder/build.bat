@echo off
setlocal
cd /D "%~dp0"

if not exist ..\build mkdir ..\build

clang -Wl,/STACK:8388608 -std=c++14 -g asset_builder_main.cpp -o ..\build\asset_builder.exe -D _CRT_SECURE_NO_WARNINGS=1

