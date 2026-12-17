# https://developer.android.com/ndk/guides/application_mk.html

NDK_TOOLCHAIN_VERSION := clang
APP_PLATFORM := android-23
APP_OPTIM := release
APP_ABI := arm64-v8a armeabi-v7a # x86

APP_CFLAGS := -DENABLE_PROFILER=1
#APP_CPPFLAGS :=
#APP_LDFLAGS :=

