@echo off
cd /d E:\Taitan\app\src\main\titan-native
call "D:\Android\ndk\28.1.13356709\ndk-build.cmd" NDK_PROJECT_PATH=. APP_BUILD_SCRIPT=.\Android.mk NDK_APPLICATION_MK=.\Application.mk APP_ABI=arm64-v8a -j8
echo EXITCODE=%ERRORLEVEL%
