@chcp 65001 > nul
@echo off
setlocal
cd /D "%~dp0"

if not exist ..\build mkdir ..\build

clang -g server.cpp -o ..\build\server.exe -D _CRT_SECURE_NO_WARNINGS=1



clang --target=wasm32 -O3 -c wasm_main_ttt.c -o wasm_main_ttt.o -msimd128 -D ENABLE_PROFILER=1
wasm-ld wasm_main_ttt.o -o wasm_main_ttt.wasm --no-entry --allow-undefined --export=update_and_render --export=get_input_buffer_ptr
