@echo off
cd /D "%~dp0"
if not exist .\build mkdir .\build
pushd .\build
START /B .\main.exe
popd
