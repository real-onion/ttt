@chcp 65001 > nul
@echo off
setlocal
cd /D "%~dp0"

pushd ..\build
.\asset_builder.exe
popd


