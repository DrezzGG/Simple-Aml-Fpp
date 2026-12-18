LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := SwipeCam
LOCAL_CPP_EXTENSION := .cpp .cc

AML_TEMPLATE_DIR := $(LOCAL_PATH)/deps/AndroidModLoader/template_of_mod
AML_PSDK_DIR := $(LOCAL_PATH)/deps/aml-psdk
SAUTILS_DIR := $(LOCAL_PATH)/deps/SAUtils

LOCAL_SRC_FILES := \
    main.cpp \
    deps/AndroidModLoader/template_of_mod/mod/logger.cpp \
    deps/AndroidModLoader/template_of_mod/mod/config.cpp

LOCAL_C_INCLUDES += \
    $(AML_TEMPLATE_DIR) \
    $(AML_PSDK_DIR) \
    $(SAUTILS_DIR)

LOCAL_CPPFLAGS += -std=c++17 -O2 -DNDEBUG
LOCAL_CFLAGS += -O2 -DNDEBUG
LOCAL_LDLIBS += -llog

include $(BUILD_SHARED_LIBRARY)
