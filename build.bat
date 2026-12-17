@chcp 65001 > nul
@echo off
cd /D "%~dp0"
if not exist build mkdir build

for %%a in (%*) do set "%%~a=1"

set MainFile=.\src\win32_main_ttt.c
set CommonCompilerFlags=-D ENABLE_ASSERTS=1 -D ENABLE_PROFILER=1 -Zi -EHa- -GR- -Gm- -Oi -MT -W4 -WX -wd4100 -wd4189 -wd4201 -wd4505 -wd4456 -nologo
set CommonLinkerFlags=-opt:ref -incremental:no gdi32.lib user32.lib winmm.lib opengl32.lib

if "%dll%"=="1" goto build_dll

cl %CommonCompilerFlags% -O2 /Fo".\build\\" /Fd".\build\\" -Fe".\build\main.exe" %MainFile% /link %CommonLinkerFlags%

if %errorlevel% equ 0 (
    echo build successful, making a debug build...
	rem make a build for the debugger
	cl %CommonCompilerFlags% -Od /Fo".\build\\" /Fd".\build\\" -Fe".\build\debug_build.exe" %MainFile% /link %CommonLinkerFlags% /MAP
) else (
    echo build error
)

:build_dll
echo building a dll...
cl %CommonCompilerFlags% .\src\ttt.c /LD /Fo".\build\\" /Fd".\build\\" /link /IMPLIB:".\build\hot_reload.lib" /EXPORT:UpdateProject /OUT:".\build\hot_reload.dll"

