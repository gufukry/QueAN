LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := pty_session
LOCAL_SRC_FILES := pty_session.cpp
LOCAL_CPPFLAGS := -std=c++17 -fexceptions
LOCAL_LDLIBS := -llog
include $(BUILD_SHARED_LIBRARY)
