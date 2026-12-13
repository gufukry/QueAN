#ifndef NATIVESURFACE_DRAW_H
#define NATIVESURFACE_DRAW_H

#include <stdio.h>
#include <stdlib.h>
#include <atomic>

#include "ImGui/imgui.h"
#include "ImGui/imgui_internal.h"
#include "native_surface/ANativeWindowCreator.h"

#include "AndroidImgui.h"
#include "TouchHelperA.h"//触摸
#include "my_imgui.h"     //字体

// 主菜单显隐切换（音量键控制） + 应用退出标志（定义在 main.cpp）
extern std::atomic<bool> g_menu_visible;
extern std::atomic<bool> g_app_running;

extern std::unique_ptr<AndroidImgui> graphics;
extern ANativeWindow *window;
extern android::ANativeWindowCreator::DisplayInfo displayInfo;// 屏幕信息
extern ImGuiWindow *g_window;// 窗口信息

extern int abs_ScreenX, abs_ScreenY;// 绝对屏幕X _ Y
extern int native_window_screen_x, native_window_screen_y;

extern ImFont* zh_font;
extern ImFont* icon_font_0;
extern ImFont* icon_font_1;
extern ImFont* icon_font_2;


// 上次UI位置
struct Last_ImRect {
    float Pos_x;
    float Pos_y;
    float Size_x;
    float Size_y;
};
extern struct Last_ImRect LastCoordinate;
//是否过录制
extern bool permeate_record;
extern bool permeate_record_ini;


extern void screen_config();// 获取屏幕信息
extern bool drawBegin();// 布局UI；返回 false 表示 surface/render context 当前不可用
extern void Layout_tick_UI(bool *main_thread_flag);
bool IsOverlayMenuDrawn(); // Render-thread state, including the closing fade.
extern void init_My_drawdata();// 初始化绘制数据

using OverlaySurfaceResetCachesFn = void (*)(bool rescan_profile);
bool CreateOverlaySurface();
bool InitOverlaySurfaceRenderer();
void ProcessOverlayMirrorDisplay(bool enabled);
bool ConsumeOverlayResizeFlag();
bool ConsumeOverlaySurfaceRecreatedFlag();
void DestroyOverlaySurface();
void SetOverlaySurfaceResetCachesCallback(OverlaySurfaceResetCachesFn callback);
bool ConsumeRestoreRootWindowAfterRecreate();

// drawBegin 检测到 ANativeWindow 尺寸/方向变化（或刚刚 recreate 完 surface）会置 true；
// 主循环须用 graphics->NewFrame(true) 让 ImGui io.DisplaySize 跟新值对齐，否则横屏后命中
// 测试仍按竖屏 DisplaySize 计算，整窗口都点不到。读后由 main loop 复位。
extern bool g_draw_needs_resize;

// 当前生效菜单的目标绘图帧率（30~240），供主循环做精确帧率节流。




#endif //NATIVESURFACE_DRAW_H
