LOCAL_PATH := $(call my-dir)

ifeq ($(strip $(PHYSX_CORE_DIR)),)
PHYSX_CORE_DIR := $(LOCAL_PATH)/third_party/physx_core
endif


# 引入freetype静态库 #
include $(CLEAR_VARS)
LOCAL_MODULE := lib_git_freetype
LOCAL_SRC_FILES := src/ImGui/misc/git_freetype/$(TARGET_ARCH_ABI)/libfreetype.a
include $(PREBUILT_STATIC_LIBRARY)


include $(CLEAR_VARS)
LOCAL_MODULE := lib_paradise_api
LOCAL_SRC_FILES := src/Android_driver/$(TARGET_ARCH_ABI)/libparadise_api.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := lib_physx_embree4
LOCAL_SRC_FILES := $(PHYSX_CORE_DIR)/embree4/lib/$(TARGET_ARCH_ABI)/libembree4.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := lib_physx_sys
LOCAL_SRC_FILES := $(PHYSX_CORE_DIR)/embree4/lib/$(TARGET_ARCH_ABI)/libsys.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := lib_physx_math
LOCAL_SRC_FILES := $(PHYSX_CORE_DIR)/embree4/lib/$(TARGET_ARCH_ABI)/libmath.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := lib_physx_tasking
LOCAL_SRC_FILES := $(PHYSX_CORE_DIR)/embree4/lib/$(TARGET_ARCH_ABI)/libtasking.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := lib_physx_simd
LOCAL_SRC_FILES := $(PHYSX_CORE_DIR)/embree4/lib/$(TARGET_ARCH_ABI)/libsimd.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := lib_physx_lexers
LOCAL_SRC_FILES := $(PHYSX_CORE_DIR)/embree4/lib/$(TARGET_ARCH_ABI)/liblexers.a
include $(PREBUILT_STATIC_LIBRARY)




include $(CLEAR_VARS)
LOCAL_MODULE := WBC

LOCAL_CFLAGS := -std=c17
LOCAL_CFLAGS += -fvisibility=hidden
LOCAL_CPPFLAGS := -std=c++17
LOCAL_CPPFLAGS += -fvisibility=hidden
LOCAL_CPPFLAGS += -fexceptions
# The recovered coordinate module relies on IEEE-754 evaluation order and
# explicit FMA operations from the supplied implementation.
LOCAL_CPPFLAGS += -fno-fast-math -ffp-contract=off

LOCAL_CPPFLAGS += -DVK_USE_PLATFORM_ANDROID_KHR
LOCAL_CPPFLAGS += -DIMGUI_IMPL_VULKAN_NO_PROTOTYPES
LOCAL_CPPFLAGS += -DIMGUI_DISABLE_DEBUG_TOOLS
LOCAL_CPPFLAGS += -DIMGUI_ENABLE_FREETYPE

LOCAL_C_INCLUDES += $(LOCAL_PATH)/include
LOCAL_C_INCLUDES += $(LOCAL_PATH)/third_party/nlohmann
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/native_surface
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Android_draw
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Android_Graphics
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Android_my_imgui
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Android_touch
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Android_driver
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/My_Utils
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui/backends
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui/misc/freetype
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui/misc/git_freetype
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV/config
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV/game
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV/game/ue4
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV/game/visibility
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV/game/physx_bridge
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV/memory
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV/render
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV/runtime
LOCAL_C_INCLUDES += $(LOCAL_PATH)/src/CODV/state
LOCAL_C_INCLUDES += $(PHYSX_CORE_DIR)/src
LOCAL_C_INCLUDES += $(PHYSX_CORE_DIR)/src/include
LOCAL_C_INCLUDES += $(PHYSX_CORE_DIR)/embree4
LOCAL_C_INCLUDES += $(PHYSX_CORE_DIR)/embree4/include
LOCAL_C_INCLUDES += $(PHYSX_CORE_DIR)/embree4/foundation



LOCAL_SRC_FILES := src/main.cpp
LOCAL_SRC_FILES += src/runtime/native_launch_config.cpp
LOCAL_SRC_FILES += src/runtime/native_diagnostics.cpp
LOCAL_SRC_FILES += src/runtime/volume_key_monitor.cpp
LOCAL_SRC_FILES += src/Android_draw/draw_Gui.cpp
LOCAL_SRC_FILES += src/Android_draw/overlay_surface.cpp
# 拆分后的 UI 模块（原 draw_Gui.cpp 5239 行已分解）
LOCAL_SRC_FILES += src/Android_draw/ui/ui_common.cpp
LOCAL_SRC_FILES += src/Android_draw/ui/dynamic_island.cpp
LOCAL_SRC_FILES += src/Android_draw/ui/startup_gate.cpp
LOCAL_SRC_FILES += src/Android_draw/ui/startup_splash.cpp
LOCAL_SRC_FILES += src/Android_draw/ui/controls.cpp
LOCAL_SRC_FILES += src/Android_touch/touch_transform.cpp
LOCAL_SRC_FILES += src/Android_touch/TouchHelperA.cpp
LOCAL_SRC_FILES += src/Android_driver/driver_integration.cpp
LOCAL_SRC_FILES += src/Android_Graphics/GraphicsManager.cpp
LOCAL_SRC_FILES += src/Android_Graphics/OpenGLGraphics.cpp
LOCAL_SRC_FILES += src/Android_Graphics/VulkanGraphics.cpp 
LOCAL_SRC_FILES += src/Android_Graphics/vulkan_wrapper.cpp
LOCAL_SRC_FILES += src/Android_my_imgui/AndroidImgui.cpp
LOCAL_SRC_FILES += src/Android_my_imgui/my_imgui.cpp
LOCAL_SRC_FILES += src/Android_my_imgui/my_imgui_impl_android.cpp
LOCAL_SRC_FILES += src/ImGui/imgui.cpp
LOCAL_SRC_FILES += src/ImGui/imgui_draw.cpp
LOCAL_SRC_FILES += src/ImGui/imgui_tables.cpp
LOCAL_SRC_FILES += src/ImGui/imgui_widgets.cpp
LOCAL_SRC_FILES += src/ImGui/backends/imgui_impl_android.cpp
LOCAL_SRC_FILES += src/ImGui/backends/imgui_impl_opengl3.cpp
LOCAL_SRC_FILES += src/ImGui/backends/imgui_impl_vulkan.cpp
LOCAL_SRC_FILES += src/ImGui/misc/freetype/imgui_freetype.cpp
LOCAL_SRC_FILES += src/My_Utils/stb_image.cpp
LOCAL_SRC_FILES += src/CODV/config/config_json.cpp
LOCAL_SRC_FILES += src/CODV/config/runtime_config.cpp
LOCAL_SRC_FILES += src/CODV/config/runtime_config_store.cpp
LOCAL_SRC_FILES += src/CODV/render/esp_assets.cpp
LOCAL_SRC_FILES += src/CODV/render/esp_projection.cpp
LOCAL_SRC_FILES += src/CODV/runtime/aim_bone_selector.cpp
LOCAL_SRC_FILES += src/CODV/runtime/aim_curve.cpp
LOCAL_SRC_FILES += src/CODV/runtime/aim_gate.cpp
LOCAL_SRC_FILES += src/CODV/runtime/anti_flash.cpp
LOCAL_SRC_FILES += src/CODV/runtime/control_runtime.cpp
LOCAL_SRC_FILES += src/CODV/runtime/control_runtime_status.cpp
LOCAL_SRC_FILES += src/CODV/runtime/overlay_config_state.cpp
LOCAL_SRC_FILES += src/CODV/runtime/codv_runtime.cpp
LOCAL_SRC_FILES += src/CODV/state/cheat_state.cpp
LOCAL_SRC_FILES += src/CODV/game/game_state.cpp
LOCAL_SRC_FILES += src/CODV/game/reader.cpp
LOCAL_SRC_FILES += src/CODV/game/reader_items.cpp
LOCAL_SRC_FILES += src/CODV/game/reader_bones.cpp
LOCAL_SRC_FILES += src/CODV/game/reader_character.cpp
LOCAL_SRC_FILES += src/CODV/game/reader_core.cpp
LOCAL_SRC_FILES += src/CODV/game/reader_position.cpp
LOCAL_SRC_FILES += src/CODV/game/recovered_coordinates.cpp
LOCAL_SRC_FILES += src/CODV/game/top_pro_coordinates.cpp
LOCAL_SRC_FILES += src/CODV/game/reader_self.cpp
LOCAL_SRC_FILES += src/CODV/game/id_catalog.cpp
LOCAL_SRC_FILES += src/CODV/game/item_catalog.cpp
LOCAL_SRC_FILES += src/CODV/game/aim/recoil_table.cpp
LOCAL_SRC_FILES += src/CODV/game/skill/skill_team.cpp
LOCAL_SRC_FILES += src/CODV/game/visibility/los_config_pump.cpp
LOCAL_SRC_FILES += src/CODV/game/visibility/visible_scene.cpp
LOCAL_SRC_FILES += src/CODV/game/visibility/dynamic_occluder.cpp
LOCAL_SRC_FILES += src/CODV/game/visibility/los_cache.cpp
LOCAL_SRC_FILES += src/CODV/game/physx_bridge/PhysxBridge.cpp
LOCAL_SRC_FILES += $(PHYSX_CORE_DIR)/src/util/struct.cpp
LOCAL_SRC_FILES += src/CODV/game/ue4/ActorArrayResolver.cpp
LOCAL_SRC_FILES += src/CODV/game/ue4/AkComponentDiscovery.cpp
LOCAL_SRC_FILES += src/CODV/game/ue4/BoneResolver.cpp
LOCAL_SRC_FILES += src/CODV/game/ue4/FNamePool.cpp
LOCAL_SRC_FILES += src/CODV/radar/radar_protocol.cpp
LOCAL_SRC_FILES += src/CODV/radar/radar_settings.cpp
LOCAL_SRC_FILES += src/CODV/radar/radar_ws_client.cpp
LOCAL_SRC_FILES += src/CODV/radar/radar_module.cpp
LOCAL_SRC_FILES += src/CODV/radar/minimap_render.cpp
    


LOCAL_LDLIBS := -llog -landroid -lEGL -lGLESv2 -lGLESv3
LOCAL_LDLIBS += -lz #freetype需要
LOCAL_LDLIBS += -ldl
LOCAL_STATIC_LIBRARIES := lib_git_freetype lib_paradise_api
LOCAL_STATIC_LIBRARIES += lib_physx_embree4 lib_physx_sys lib_physx_math lib_physx_tasking lib_physx_simd lib_physx_lexers

include $(BUILD_EXECUTABLE) #可执行文件
