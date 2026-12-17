@echo off
set APK=ttt.apk
if "%BUILD_TOOLS%" equ "" set goto error_env_not_set
if "%ANDROID_SDK%" equ "" set goto error_env_not_set


"%ANDROID_SDK%\platform-tools\adb.exe" install --no-incremental -r build\%APK%
if ERRORLEVEL 1 exit /b 1

for /f "tokens=1-2" %%a in ('"%ANDROID_SDK%\build-tools\%BUILD_TOOLS%\aapt.exe" dump badging build\%APK%') do (
  if "%%a" equ "package:" (
    for /f "tokens=2 delims='" %%v in ("%%b") do (
      set PACKAGE=%%v
    )
  ) else if "%%a" equ "launchable-activity:" (
    for /f "tokens=2 delims='" %%v in ("%%b") do (
      set ACTIVITY=%%v
    )
  )
)

"%ANDROID_SDK%\platform-tools\adb.exe" shell am start -n %PACKAGE%/%ACTIVITY%
if ERRORLEVEL 1 exit /b 1
goto :EOF

:error_env_not_set
echo "At least one of the environment variables isn't set!"
exit /b 1
