@echo off
cd /d E:\Taitan\app\src\main\titan-native
call "D:\Android\ndk\28.1.13356709\ndk-build.cmd" NDK_PROJECT_PATH=. NDK_APPLICATION_MK=.\Application.mk APP_BUILD_SCRIPT=.\Android.mk APP_ABI=arm64-v8a obj/local/arm64-v8a/objs/WBC/src/CODV/runtime/control_runtime.o
echo EXITCODE=%ERRORLEVEL%
