@chcp 65001 > nul
@echo off
setlocal
cd /D "%~dp0"
if not exist .\build mkdir .\build

set APK=ttt.apk

if "%ANDROID_NDK%" equ "" goto error_env_not_set
if "%ANDROID_SDK%" equ "" goto error_env_not_set
if "%JAVA_JDK%" equ "" goto error_env_not_set
if "%BUILD_TOOLS%" equ "" goto error_env_not_set
if "%ANDROID_PLATFORM%" equ "" goto error_env_not_set
set JAVA_HOME=%JAVA_JDK%

call "%ANDROID_NDK%\ndk-build.cmd" -j4 NDK_LIBS_OUT=jniLibs\lib || exit /b 1
if ERRORLEVEL 1 exit /b 1

"%ANDROID_SDK%\build-tools\%BUILD_TOOLS%\aapt.exe" package -f -M AndroidManifest.xml -I "%ANDROID_SDK%\platforms\%ANDROID_PLATFORM%\android.jar" -A ..\assets -F build\%APK%.build jniLibs
if ERRORLEVEL 1 exit /b 1

if not exist .keystore (
  "%JAVA_JDK%\bin\keytool.exe" -genkey -dname "CN=Android Debug, O=Android, C=US" -keystore .keystore -alias androiddebugkey -storepass android -keypass android -keyalg RSA -validity 30000
  if ERRORLEVEL 1 exit /b 1
)

"%ANDROID_SDK%\build-tools\%BUILD_TOOLS%\zipalign.exe" -f 4 build\%APK%.build build\%APK%
if ERRORLEVEL 1 exit /b 1

rem  Supress warning. Something about unnamed native module calling protected function,
rem  like a library that we compile being able to bypass java memory model and thus
rem  break memory safety guarantees.
set "JAVA_TOOL_OPTIONS=--enable-native-access=ALL-UNNAMED"

"%ANDROID_SDK%\build-tools\%BUILD_TOOLS%\apksigner.bat" sign --ks .keystore --ks-key-alias androiddebugkey --ks-pass pass:android build\%APK%
if ERRORLEVEL 1 exit /b 1
goto :EOF

:error_env_not_set
echo "At least one of the environment variables isn't set!"
exit /b 1
