@echo off
setlocal
cd /D "%~dp0"

if not exist ..\build mkdir ..\build

clang -Wl,/STACK:8388608 -std=c++14 -g tls_main.cpp -o ..\build\tls_main.exe -D _CRT_SECURE_NO_WARNINGS=1

