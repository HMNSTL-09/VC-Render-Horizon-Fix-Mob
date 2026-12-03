LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE    := RenderHorizonFix
LOCAL_SRC_FILES := main.cpp
LOCAL_C_INCLUDES += $(LOCAL_PATH)
LOCAL_CFLAGS    += -O2 -mfloat-abi=softfp -DNDEBUG -fvisibility=hidden
LOCAL_CPPFLAGS  += -std=c++17 -fno-rtti -fno-exceptions
LOCAL_LDLIBS    += -llog
include $(BUILD_SHARED_LIBRARY)
