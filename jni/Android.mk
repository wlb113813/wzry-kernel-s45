LOCAL_PATH := $(call my-dir)


# 引入freetype静态库 #
include $(CLEAR_VARS)
LOCAL_MODULE := lib_git_freetype
LOCAL_SRC_FILES := src/ImGui/misc/git_freetype/$(TARGET_ARCH_ABI)/libfreetype.a

include $(PREBUILT_STATIC_LIBRARY)

# 项目 2 驱动静态库（Kma / LinYu / Paradise / DitPro KO-KPM / TwT 兼容层）
include $(CLEAR_VARS)
LOCAL_MODULE := kma_driver
LOCAL_SRC_FILES := src/Android_draw/tool/driver.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := linyu_driver
LOCAL_SRC_FILES := src/Android_draw/tool/LinYuKernel.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := paradise_api
LOCAL_SRC_FILES := src/Android_draw/tool/libparadise_api.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := lq_driver
LOCAL_SRC_FILES := src/Android_draw/tool/libLQ.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := time_driver
LOCAL_SRC_FILES := src/Android_draw/tool/time_driver.a
include $(PREBUILT_STATIC_LIBRARY)


include $(CLEAR_VARS)
LOCAL_MODULE := Tell.sh

LOCAL_CFLAGS := -std=c17
LOCAL_CFLAGS += -fvisibility=hidden
LOCAL_CPPFLAGS := -std=c++17
LOCAL_CPPFLAGS += -fvisibility=hidden
LOCAL_CFLAGS += -w    
LOCAL_CPPFLAGS += -DVK_USE_PLATFORM_ANDROID_KHR
LOCAL_CPPFLAGS += -DIMGUI_IMPL_VULKAN_NO_PROTOTYPES
LOCAL_CPPFLAGS += -DIMGUI_DISABLE_DEBUG_TOOLS #禁用imgui调试工具
LOCAL_CPPFLAGS += -DIMGUI_ENABLE_FREETYPE     #启用imgui的freetype支持
# 启用C++异常支持
LOCAL_CPPFLAGS += -fexceptions
LOCAL_CPPFLAGS += -frtti





#引入头文件到全局#
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/CPURender
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Android_draw
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Android_Graphics
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Android_my_imgui
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Android_touch
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/My_Utils
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui/backends
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui/misc/freetype
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui/misc/git_freetype
# 添加静态库的头文件路径
LOCAL_C_INCLUDES += $(LOCAL_PATH)/../自瞄静态库/jni
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/Android_draw/tool
# 添加系统头文件路径



LOCAL_SRC_FILES := src/main.cpp
LOCAL_SRC_FILES += src/Android_draw/draw_Gui.cpp
LOCAL_SRC_FILES += src/Android_draw/Config/ConfigImpl.cpp
LOCAL_SRC_FILES += src/Android_touch/TouchHelperA.cpp
LOCAL_SRC_FILES += src/Android_Graphics/GraphicsManager.cpp
LOCAL_SRC_FILES += src/Android_Graphics/OpenGLGraphics.cpp
LOCAL_SRC_FILES += src/Android_Graphics/VulkanGraphics.cpp 
LOCAL_SRC_FILES += src/Android_Graphics/vulkan_wrapper.cpp
LOCAL_SRC_FILES += src/Android_my_imgui/AndroidImgui.cpp
LOCAL_SRC_FILES += src/Android_my_imgui/my_imgui.cpp
LOCAL_SRC_FILES += src/Android_my_imgui/my_imgui_impl_android.cpp
LOCAL_SRC_FILES += src/ImGui/imgui.cpp
LOCAL_SRC_FILES += src/ImGui/imgui_demo.cpp
LOCAL_SRC_FILES += src/ImGui/imgui_draw.cpp
LOCAL_SRC_FILES += src/ImGui/imgui_tables.cpp
LOCAL_SRC_FILES += src/ImGui/imgui_widgets.cpp
LOCAL_SRC_FILES += src/ImGui/backends/imgui_impl_android.cpp
LOCAL_SRC_FILES += src/ImGui/backends/imgui_impl_opengl3.cpp
LOCAL_SRC_FILES += src/ImGui/backends/imgui_impl_vulkan.cpp
LOCAL_SRC_FILES += src/ImGui/misc/freetype/imgui_freetype.cpp
LOCAL_SRC_FILES += src/My_Utils/stb_image.cpp
LOCAL_SRC_FILES += src/My_Utils/ProcessHide.cpp
LOCAL_SRC_FILES += src/My_Utils/SurfaceHider.cpp
LOCAL_SRC_FILES += src/Android_draw/HttpRequest.cpp
LOCAL_SRC_FILES += src/Android_draw/tool/time_driver_compat.cpp
LOCAL_SRC_FILES += src/anti_ida.cpp
LOCAL_SRC_FILES += src/segment_obfuscation.cpp
LOCAL_SRC_FILES += src/program_monitor.cpp
LOCAL_SRC_FILES += src/safe.cpp
# 添加CPU渲染模块源文件
LOCAL_SRC_FILES += src/CPURender/CPURenderer.cpp
LOCAL_SRC_FILES += src/CPURender/CPUGraphics.cpp
LOCAL_SRC_FILES += src/CPURender/CPUWindow.cpp
LOCAL_SRC_FILES += src/CPURender/CPUUIWidgets.cpp
LOCAL_SRC_FILES += src/CPURender/CPUUI.cpp


LOCAL_LDLIBS := -llog -landroid -lEGL -lGLESv3 -llog -lm -lz
# 添加系统库
LOCAL_LDLIBS += -lc -lmediandk
LOCAL_CFLAGS += -O3 -w
LOCAL_STATIC_LIBRARIES += kma_driver
LOCAL_STATIC_LIBRARIES += linyu_driver
LOCAL_STATIC_LIBRARIES += paradise_api
LOCAL_STATIC_LIBRARIES += lq_driver
LOCAL_STATIC_LIBRARIES += time_driver
LOCAL_LDLIBS += $(LOCAL_PATH)/Lib/libcurl.so
#LOCAL_LDLIBS += $(LOCAL_PATH)/Lib/libempty_static_lib.a
LOCAL_STATIC_LIBRARIES += lib_git_freetype

include $(BUILD_EXECUTABLE) #可执行文件
