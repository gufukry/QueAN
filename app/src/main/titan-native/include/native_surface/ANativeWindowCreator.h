/*
 * ANativeWindowCreator.h —— Taitan overlay surface bootstrap.
 *
 * 基于 Bzi-Han / AFan4724 的 AndroidSurfaceImgui 思路重写，关键不同点：
 *   1. 所有 dlsym 解析的函数指针在调用前都先做 nullptr 守护，避免 OEM ROM
 *      （如 OnePlus PKG110 / Android 16）改名 / 移除符号时 PC=0 SIGSEGV。
 *   2. 符号解析采用「标准基线 + 版本 patchesTable」结构，复用 CODV/Easy 的
 *      稳定模式；Android 14+ 同时尝试旧 `android::LayerMetadata` 与新
 *      `android::gui::LayerMetadata` 两套符号，命中任一即可降级运行。
 *   3. 保留 Taitan 的外部 API：Create / Destroy / SetLayer / GetDisplayInfo /
 *      ProcessMirrorDisplay / ClearProcessMirrorDisplayCaches /
 *      Cleanup / GetCachedSurfaceCount / EnableAutoMirrorDisplay。
 *   4. mirror display 的缩放 / 位置 / 方向适配逻辑保留，行为与旧版等价。
 *
 * Tombstone 链路（已修复）：
 *   ProcessMirrorDisplay → MirrorSurface → SurfaceComposerClient__MirrorSurface (nullptr)
 *   GetComposerInstance → SurfaceComposerClient::ctor → __Constructor (nullptr)
 *   CreateSurface → LayerMetadata::ctor → LayerMetadata__Constructor (nullptr)
 */

#ifndef A_NATIVE_WINDOW_CREATOR_H
#define A_NATIVE_WINDOW_CREATOR_H

#include <android/native_window.h>
#include <android/log.h>
#include <dlfcn.h>
#include <sys/system_properties.h>

#include <pthread.h>

#include <cerrno>
#include <chrono>
#include <climits>
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#ifndef SURFACE_LOG_TAG
#define SURFACE_LOG_TAG "AImGui"
#endif

#ifndef SURFACE_LOG_ENABLE
#define SURFACE_LOG_ENABLE 1
#endif

#if SURFACE_LOG_ENABLE
#define SURFACE_LOG_ERROR(fmt, ...) \
    __android_log_print(ANDROID_LOG_ERROR, SURFACE_LOG_TAG, "[-] " fmt __VA_OPT__(, ) __VA_ARGS__)
#define SURFACE_LOG_WARN(fmt, ...) \
    __android_log_print(ANDROID_LOG_WARN,  SURFACE_LOG_TAG, "[!] " fmt __VA_OPT__(, ) __VA_ARGS__)
#else
#define SURFACE_LOG_ERROR(fmt, ...) ((void)0)
#define SURFACE_LOG_WARN(fmt, ...)  ((void)0)
#endif
#define SURFACE_LOG_INFO(fmt, ...)  ((void)0)
#define SURFACE_LOG_DEBUG(fmt, ...) ((void)0)

#define ResolveMethod(ClassName, MethodName, Handle, MethodSignature)                                                \
    do {                                                                                                             \
        ClassName##__##MethodName = reinterpret_cast<decltype(ClassName##__##MethodName)>(                           \
            symbolMethod.Find(Handle, MethodSignature));                                                              \
        if (nullptr == ClassName##__##MethodName) {                                                                  \
            SURFACE_LOG_WARN("Method not found: %s -> %s::%s", MethodSignature, #ClassName, #MethodName);            \
        }                                                                                                            \
    } while (0)

namespace android {

    namespace detail {
        namespace ui {
            struct LayerStack {
                uint32_t id = UINT32_MAX;
            };

            enum class Rotation {
                Rotation0 = 0,
                Rotation90 = 1,
                Rotation180 = 2,
                Rotation270 = 3
            };

            struct Size {
                int32_t width = -1;
                int32_t height = -1;
            };

            struct DisplayState {
                LayerStack layerStack;
                Rotation orientation = Rotation::Rotation0;
                Size layerStackSpaceRect;
            };

            typedef int64_t nsecs_t;
            struct DisplayInfo {
                uint32_t w{0};
                uint32_t h{0};
                float xdpi{0};
                float ydpi{0};
                float fps{0};
                float density{0};
                uint8_t orientation{0};
                bool secure{false};
                nsecs_t appVsyncOffset{0};
                nsecs_t presentationDeadline{0};
                uint32_t viewportW{0};
                uint32_t viewportH{0};
            };

            enum class DisplayType {
                DisplayIdMain = 0,
                DisplayIdHdmi = 1
            };

            struct PhysicalDisplayId {
                uint64_t value;
            };

            struct Rect {
                int32_t left;
                int32_t top;
                int32_t right;
                int32_t bottom;
            };
        } // namespace ui

        struct String8;
        struct LayerMetadata;
        struct Surface;
        struct SurfaceControl;
        struct SurfaceComposerClientTransaction;
        struct SurfaceComposerClient;

        template <typename any_t>
        struct StrongPointer {
            union {
                any_t *pointer;
                char padding[sizeof(std::max_align_t)];
            };

            inline any_t *operator->() const { return pointer; }
            inline any_t *get() const { return pointer; }
            inline explicit operator bool() const { return nullptr != pointer; }
        };

        struct Functionals {
            struct SymbolMethod {
                void *(*Open)(const char *filename, int flag) = nullptr;
                void *(*Find)(void *handle, const char *symbol) = nullptr;
                int (*Close)(void *handle) = nullptr;
            };

            size_t systemVersion = 13;
            bool composerClientUsable = false;

            void (*RefBase__IncStrong)(void *thiz, void *id) = nullptr;
            void (*RefBase__DecStrong)(void *thiz, void *id) = nullptr;

            void (*String8__Constructor)(void *thiz, const char *const data) = nullptr;
            void (*String8__Destructor)(void *thiz) = nullptr;

            void (*LayerMetadata__Constructor)(void *thiz) = nullptr;
            void (*LayerMetadata__setInt32)(void *thiz, uint32_t key, int32_t value) = nullptr;

            void (*SurfaceComposerClient__Constructor)(void *thiz) = nullptr;
            void (*SurfaceComposerClient__Destructor)(void *thiz) = nullptr;
            StrongPointer<void> (*SurfaceComposerClient__CreateSurface)(void *thiz, void *name, uint32_t w, uint32_t h, int32_t format, uint32_t flags, void *parentHandle, void *layerMetadata, uint32_t *outTransformHint) = nullptr;
            StrongPointer<void> (*SurfaceComposerClient__CreateSurface_and9)(void *thiz, void *name, uint32_t w, uint32_t h, int32_t format, uint32_t flags, void *parentHandle, int32_t windowType, int32_t ownerUid) = nullptr;
            StrongPointer<void> (*SurfaceComposerClient__MirrorSurface)(void *thiz, void *mirrorFromSurface) = nullptr;
            // Android 14+ adds a parent SurfaceControl parameter to mirrorSurface.
            StrongPointer<void> (*SurfaceComposerClient__MirrorSurface2)(void *thiz, void *mirrorFromSurface, void *parent) = nullptr;
            StrongPointer<void> (*SurfaceComposerClient__GetInternalDisplayToken)() = nullptr;
            StrongPointer<void> (*SurfaceComposerClient__GetBuiltInDisplay)(ui::DisplayType type) = nullptr;
            int32_t (*SurfaceComposerClient__GetDisplayState)(StrongPointer<void> &display, ui::DisplayState *displayState) = nullptr;
            int32_t (*SurfaceComposerClient__GetDisplayInfo)(StrongPointer<void> &display, ui::DisplayInfo *displayInfo) = nullptr;
            std::vector<ui::PhysicalDisplayId> (*SurfaceComposerClient__GetPhysicalDisplayIds)() = nullptr;
            StrongPointer<void> (*SurfaceComposerClient__GetPhysicalDisplayToken)(ui::PhysicalDisplayId displayId) = nullptr;

            void (*SurfaceComposerClient__Transaction__Constructor)(void *thiz) = nullptr;
            void (*SurfaceComposerClient__Transaction__Destructor)(void *thiz) = nullptr;
            void *(*SurfaceComposerClient__Transaction__SetLayer)(void *thiz, StrongPointer<void> &surfaceControl, int32_t z) = nullptr;
            void *(*SurfaceComposerClient__Transaction__SetTrustedOverlay)(void *thiz, StrongPointer<void> &surfaceControl, bool isTrustedOverlay) = nullptr;
            void *(*SurfaceComposerClient__Transaction__SetLayerStack)(void *thiz, StrongPointer<void> &surfaceControl, uint32_t layerStack) = nullptr;
            void *(*SurfaceComposerClient__Transaction__Show)(void *thiz, StrongPointer<void> &surfaceControl) = nullptr;
            void *(*SurfaceComposerClient__Transaction__Hide)(void *thiz, StrongPointer<void> &surfaceControl) = nullptr;
            void *(*SurfaceComposerClient__Transaction__Reparent)(void *thiz, StrongPointer<void> &surfaceControl, StrongPointer<void> &newParentHandle) = nullptr;
            void *(*SurfaceComposerClient__Transaction__SetMatrix)(void *thiz, StrongPointer<void> &surfaceControl, float dsdx, float dtdx, float dtdy, float dsdy) = nullptr;
            void *(*SurfaceComposerClient__Transaction__SetPosition)(void *thiz, StrongPointer<void> &surfaceControl, float x, float y) = nullptr;
            void *(*SurfaceComposerClient__Transaction__SetAlpha)(void *thiz, StrongPointer<void> &surfaceControl, float alpha) = nullptr;
            void *(*SurfaceComposerClient__Transaction__SetCrop)(void *thiz, StrongPointer<void> &surfaceControl, const ui::Rect &crop) = nullptr;
            void *(*SurfaceComposerClient__Transaction__SetCornerRadius)(void *thiz, StrongPointer<void> &surfaceControl, float cornerRadius) = nullptr;
            int32_t (*SurfaceComposerClient__Transaction__Apply)(void *thiz, bool synchronous, bool oneWay) = nullptr;

            int32_t (*SurfaceControl__Validate)(void *thiz) = nullptr;
            StrongPointer<Surface> (*SurfaceControl__GetSurface)(void *thiz) = nullptr;
            void (*SurfaceControl__DisConnect)(void *thiz) = nullptr;

            Functionals(const SymbolMethod &symbolMethod) {
                if (!symbolMethod.Open || !symbolMethod.Find || !symbolMethod.Close) {
                    SURFACE_LOG_ERROR("SymbolMethod table incomplete, abort dlsym phase");
                    return;
                }

                std::string systemVersionString(128, 0);
                int len = __system_property_get("ro.build.version.release", systemVersionString.data());
                if (len > 0) {
                    systemVersionString.resize(len);
                    try {
                        systemVersion = std::stoi(systemVersionString);
                    } catch (...) {
                        systemVersion = 13;
                    }
                }
                if (9 > systemVersion) {
                    SURFACE_LOG_ERROR("Unsupported system version: %zu", systemVersion);
                    return;
                }

#ifdef __LP64__
                auto libgui = symbolMethod.Open("/system/lib64/libgui.so", RTLD_LAZY);
                auto libutils = symbolMethod.Open("/system/lib64/libutils.so", RTLD_LAZY);
#else
                auto libgui = symbolMethod.Open("/system/lib/libgui.so", RTLD_LAZY);
                auto libutils = symbolMethod.Open("/system/lib/libutils.so", RTLD_LAZY);
#endif
                if (!libgui || !libutils) {
                    SURFACE_LOG_ERROR("dlopen libgui/libutils failed: libgui=%p libutils=%p", libgui, libutils);
                    if (libgui) symbolMethod.Close(libgui);
                    if (libutils) symbolMethod.Close(libutils);
                    return;
                }

                ResolveMethod(RefBase, IncStrong, libutils, "_ZNK7android7RefBase9incStrongEPKv");
                ResolveMethod(RefBase, DecStrong, libutils, "_ZNK7android7RefBase9decStrongEPKv");
                ResolveMethod(String8, Constructor, libutils, "_ZN7android7String8C2EPKc");
                ResolveMethod(String8, Destructor, libutils, "_ZN7android7String8D2Ev");

                // LayerMetadata：Android 14 起符号从 android::LayerMetadata 迁到 android::gui::LayerMetadata。
                // 两套都尝试，命中任一即可让 OEM ROM 兜底通过。
                ResolveMethod(LayerMetadata, Constructor, libgui, "_ZN7android13LayerMetadataC2Ev");
                if (LayerMetadata__Constructor == nullptr) {
                    LayerMetadata__Constructor = reinterpret_cast<decltype(LayerMetadata__Constructor)>(
                        symbolMethod.Find(libgui, "_ZN7android3gui13LayerMetadataC2Ev"));
                }
                ResolveMethod(LayerMetadata, setInt32, libgui, "_ZN7android13LayerMetadata8setInt32Eji");

                ResolveMethod(SurfaceComposerClient, Constructor, libgui, "_ZN7android21SurfaceComposerClientC2Ev");

                // 基线 CreateSurface（Android 12-13 三参 sp<IBinder>+LayerMetadata 版本，覆盖率最高）
                ResolveMethod(SurfaceComposerClient, CreateSurface, libgui,
                              "_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8EjjijRKNS_2spINS_7IBinderEEENS_13LayerMetadataEPj");

                ResolveMethod(SurfaceComposerClient, GetInternalDisplayToken, libgui,
                              "_ZN7android21SurfaceComposerClient23getInternalDisplayTokenEv");
                ResolveMethod(SurfaceComposerClient, GetDisplayState, libgui,
                              "_ZN7android21SurfaceComposerClient15getDisplayStateERKNS_2spINS_7IBinderEEEPNS_2ui12DisplayStateE");
                ResolveMethod(SurfaceComposerClient, GetDisplayInfo, libgui,
                              "_ZN7android21SurfaceComposerClient14getDisplayInfoERKNS_2spINS_7IBinderEEEPNS_11DisplayInfoE");
                ResolveMethod(SurfaceComposerClient, GetPhysicalDisplayIds, libgui,
                              "_ZN7android21SurfaceComposerClient21getPhysicalDisplayIdsEv");
                ResolveMethod(SurfaceComposerClient, GetPhysicalDisplayToken, libgui,
                              "_ZN7android21SurfaceComposerClient23getPhysicalDisplayTokenENS_17PhysicalDisplayIdE");
                if (11 <= systemVersion) {
                    ResolveMethod(SurfaceComposerClient, MirrorSurface, libgui,
                                  "_ZN7android21SurfaceComposerClient13mirrorSurfaceEPNS_14SurfaceControlE");
                    SurfaceComposerClient__MirrorSurface2 =
                        reinterpret_cast<decltype(SurfaceComposerClient__MirrorSurface2)>(
                            symbolMethod.Find(libgui,
                                "_ZN7android21SurfaceComposerClient13mirrorSurfaceEPNS_14SurfaceControlES2_"));
                }

                ResolveMethod(SurfaceComposerClient__Transaction, Constructor, libgui,
                              "_ZN7android21SurfaceComposerClient11TransactionC2Ev");
                ResolveMethod(SurfaceComposerClient__Transaction, Destructor, libgui,
                              "_ZN7android21SurfaceComposerClient11TransactionD2Ev");
                ResolveMethod(SurfaceComposerClient__Transaction, SetLayer, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction8setLayerERKNS_2spINS_14SurfaceControlEEEi");
                ResolveMethod(SurfaceComposerClient__Transaction, Show, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction4showERKNS_2spINS_14SurfaceControlEEE");
                ResolveMethod(SurfaceComposerClient__Transaction, Hide, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction4hideERKNS_2spINS_14SurfaceControlEEE");
                ResolveMethod(SurfaceComposerClient__Transaction, SetTrustedOverlay, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction17setTrustedOverlayERKNS_2spINS_14SurfaceControlEEEb");
                ResolveMethod(SurfaceComposerClient__Transaction, Reparent, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction8reparentERKNS_2spINS_14SurfaceControlEEES6_");
                ResolveMethod(SurfaceComposerClient__Transaction, SetMatrix, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction9setMatrixERKNS_2spINS_14SurfaceControlEEEffff");
                ResolveMethod(SurfaceComposerClient__Transaction, SetPosition, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction11setPositionERKNS_2spINS_14SurfaceControlEEEff");
                ResolveMethod(SurfaceComposerClient__Transaction, SetAlpha, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction8setAlphaERKNS_2spINS_14SurfaceControlEEEf");
                ResolveMethod(SurfaceComposerClient__Transaction, SetCrop, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction7setCropERKNS_2spINS_14SurfaceControlEEERKNS_4RectE");
                ResolveMethod(SurfaceComposerClient__Transaction, SetCornerRadius, libgui,
                              "_ZN7android21SurfaceComposerClient11Transaction15setCornerRadiusERKNS_2spINS_14SurfaceControlEEEf");
                if (13 <= systemVersion) {
                    ResolveMethod(SurfaceComposerClient__Transaction, SetLayerStack, libgui,
                                  "_ZN7android21SurfaceComposerClient11Transaction13setLayerStackERKNS_2spINS_14SurfaceControlEEENS_2ui10LayerStackE");
                }
                // Apply：Android 9-12 双参，Android 13+ 三参；按版本分别解析。
                if (12 >= systemVersion) {
                    ResolveMethod(SurfaceComposerClient__Transaction, Apply, libgui,
                                  "_ZN7android21SurfaceComposerClient11Transaction5applyEb");
                } else {
                    ResolveMethod(SurfaceComposerClient__Transaction, Apply, libgui,
                                  "_ZN7android21SurfaceComposerClient11Transaction5applyEbb");
                }

                ResolveMethod(SurfaceControl, Validate, libgui, "_ZNK7android14SurfaceControl8validateEv");
                ResolveMethod(SurfaceControl, GetSurface, libgui, "_ZN7android14SurfaceControl10getSurfaceEv");
                if (SurfaceControl__GetSurface == nullptr) {
                    SurfaceControl__GetSurface = reinterpret_cast<decltype(SurfaceControl__GetSurface)>(
                        symbolMethod.Find(libgui, "_ZNK7android14SurfaceControl10getSurfaceEv"));
                }
                ResolveMethod(SurfaceControl, DisConnect, libgui, "_ZN7android14SurfaceControl10disconnectEv");

                // 版本特定 patches。dlsym 命中即覆盖基线；未命中则保持已有指针，调用前的 nullptr 守护负责降级。
                static const std::unordered_map<size_t, std::vector<std::pair<void **, const char *>>> patchesTable = {
                    // Android 17 moved LayerMetadata into android::gui and kept the
                    // createSurface ABI with the gui::LayerMetadata parameter.
                    {17, {
                        {reinterpret_cast<void **>(&LayerMetadata__Constructor),
                         "_ZN7android3gui13LayerMetadataC2Ev"},
                        {reinterpret_cast<void **>(&SurfaceComposerClient__CreateSurface),
                         "_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8EjjiiRKNS_2spINS_7IBinderEEERKNS_3gui13LayerMetadataEPj"},
                    }},
                    {16, {
                        {reinterpret_cast<void **>(&LayerMetadata__Constructor), "_ZN7android3gui13LayerMetadataC2Ev"},
                        {reinterpret_cast<void **>(&SurfaceComposerClient__CreateSurface),
                         "_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8EjjiiRKNS_2spINS_7IBinderEEENS_3gui13LayerMetadataEPj"},
                    }},
                    {15, {
                        {reinterpret_cast<void **>(&LayerMetadata__Constructor), "_ZN7android3gui13LayerMetadataC2Ev"},
                        {reinterpret_cast<void **>(&SurfaceComposerClient__CreateSurface),
                         "_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8EjjiiRKNS_2spINS_7IBinderEEENS_3gui13LayerMetadataEPj"},
                    }},
                    {14, {
                        {reinterpret_cast<void **>(&LayerMetadata__Constructor), "_ZN7android3gui13LayerMetadataC2Ev"},
                        {reinterpret_cast<void **>(&SurfaceComposerClient__CreateSurface),
                         "_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8EjjiiRKNS_2spINS_7IBinderEEENS_3gui13LayerMetadataEPj"},
                    }},
                    {11, {
                        {reinterpret_cast<void **>(&SurfaceComposerClient__CreateSurface),
                         "_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8EjjijPNS_14SurfaceControlENS_13LayerMetadataEPj"},
                    }},
                    {10, {
                        {reinterpret_cast<void **>(&SurfaceComposerClient__CreateSurface),
                         "_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8EjjijPNS_14SurfaceControlENS_13LayerMetadataE"},
                    }},
                    {9, {
                        {reinterpret_cast<void **>(&SurfaceComposerClient__CreateSurface_and9),
                         "_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8EjjijPNS_14SurfaceControlEii"},
                        {reinterpret_cast<void **>(&SurfaceComposerClient__GetBuiltInDisplay),
                         "_ZN7android21SurfaceComposerClient17getBuiltInDisplayEi"},
                    }},
                };

                auto it = patchesTable.find(systemVersion);
                if (it != patchesTable.end()) {
                    for (const auto &[slot, signature] : it->second) {
                        void *resolved = symbolMethod.Find(libgui, signature);
                        if (resolved != nullptr) {
                            *slot = resolved;
                        } else {
                            SURFACE_LOG_WARN("Patch symbol missing: %s", signature);
                        }
                    }
                }

                // 只有最关键的「构造 SurfaceComposerClient」可用时才标记可用，
                // 这把 Taitan 之前的「GetComposerInstance 第一次调用就 PC=0」改成可控降级。
                composerClientUsable = (SurfaceComposerClient__Constructor != nullptr) &&
                                       (RefBase__IncStrong != nullptr);

                symbolMethod.Close(libutils);
                symbolMethod.Close(libgui);
            }

            static const Functionals &GetInstance(
                const SymbolMethod &symbolMethod = {.Open = dlopen, .Find = dlsym, .Close = dlclose}) {
                static Functionals functionals(symbolMethod);
                return functionals;
            }
        };

        struct String8 {
            char data[1024]{};

            String8(const char *const string) {
                auto &fn = Functionals::GetInstance();
                if (fn.String8__Constructor != nullptr) {
                    fn.String8__Constructor(data, string);
                }
            }

            ~String8() {
                auto &fn = Functionals::GetInstance();
                if (fn.String8__Destructor != nullptr) {
                    fn.String8__Destructor(data);
                }
            }

            operator void *() { return reinterpret_cast<void *>(data); }
        };

        struct LayerMetadata {
            char data[1024]{};

            LayerMetadata() {
                auto &fn = Functionals::GetInstance();
                // Android 9 一开始这块就不存在；其他版本如果 dlsym 失败就让 data 保持 0 初始化。
                if (9 < fn.systemVersion && fn.LayerMetadata__Constructor != nullptr) {
                    fn.LayerMetadata__Constructor(data);
                }
            }

            void setInt32(uint32_t key, int32_t value) {
                auto &fn = Functionals::GetInstance();
                if (fn.LayerMetadata__setInt32 != nullptr) {
                    fn.LayerMetadata__setInt32(data, key, value);
                }
            }

            operator void *() {
                if (9 < Functionals::GetInstance().systemVersion)
                    return reinterpret_cast<void *>(data);
                return nullptr;
            }
        };

        struct Surface {};

        struct SurfaceControl {
            void *data;
            int32_t width;
            int32_t height;
            bool skipScreenshot;
            std::string name;

            SurfaceControl() : data(nullptr), width(-1), height(-1), skipScreenshot(false) {}
            SurfaceControl(void *data_,
                           int32_t width_ = -1,
                           int32_t height_ = -1,
                           bool skipScreenshot_ = false,
                           std::string name_ = {})
                : data(data_),
                  width(width_),
                  height(height_),
                  skipScreenshot(skipScreenshot_),
                  name(std::move(name_)) {}

            bool EligibleForMirror() const {
                return data != nullptr && !skipScreenshot && width > 0 && height > 0;
            }

            int32_t Validate() {
                auto &fn = Functionals::GetInstance();
                if (data == nullptr || fn.SurfaceControl__Validate == nullptr) return 0;
                return fn.SurfaceControl__Validate(data);
            }

            Surface *GetSurface() {
                auto &fn = Functionals::GetInstance();
                if (data == nullptr || fn.SurfaceControl__GetSurface == nullptr) return nullptr;
                auto result = fn.SurfaceControl__GetSurface(data);
                return reinterpret_cast<Surface *>(
                    reinterpret_cast<size_t>(result.pointer) + sizeof(std::max_align_t) / 2);
            }

            void DisConnect() {
                auto &fn = Functionals::GetInstance();
                if (data == nullptr || fn.SurfaceControl__DisConnect == nullptr) return;
                fn.SurfaceControl__DisConnect(data);
            }

            void DestroySurface(Surface *surface) {
                auto &fn = Functionals::GetInstance();
                if (data == nullptr || surface == nullptr) return;
                if (fn.RefBase__DecStrong != nullptr) {
                    fn.RefBase__DecStrong(
                        reinterpret_cast<Surface *>(
                            reinterpret_cast<size_t>(surface) - sizeof(std::max_align_t) / 2),
                        this);
                }
                DisConnect();
                if (fn.RefBase__DecStrong != nullptr) {
                    fn.RefBase__DecStrong(data, this);
                }
            }
        };

        struct SurfaceComposerClientTransaction {
            char data[1024]{};

            SurfaceComposerClientTransaction() {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__Constructor != nullptr) {
                    fn.SurfaceComposerClient__Transaction__Constructor(data);
                }
            }

            // === 启动崩溃根因修复（overlay 永不出现 / 手动执行分段错误）===
            // android::SurfaceComposerClient::Transaction 是含 std::unordered_map<sp<IBinder>,…> /
            // sp<> 智能指针的复杂 C++ 对象。把它构造进裸 char[1024] 后，再调用外部 dlsym 解析出的
            // TransactionD2Ev 去析构，在部分 ROM 上会在析构途中抛出 C++ 异常（bad_alloc/length_error）；
            // 而本可执行文件与重建的 libgui 帧之间的栈回退不可靠，异常传播时崩在
            // __unw_get_proc_info(PC=0) → SIGSEGV（tombstone_19/23/24 均为此点）。
            //
            // 实测可完美运行的参考实现 (ChinTest1.46) 的 SurfaceComposerClientTransaction *没有析构函数*，
            // 且其 transaction 恒为 static：构造一次、apply() 后内部容器已被清空、从不析构。
            // 这里对齐该已验证行为——绝不调用 TransactionD2Ev。apply() 已把状态提交给 SurfaceFlinger
            // 并清空容器，遗留的空容器骨架极小可忽略；换来的是彻底消除启动崩溃。
            // （构造 / SetLayer / SetTrustedOverlay / Apply 都保留，参考实现同样执行这些操作且安全。）
            ~SurfaceComposerClientTransaction() = default;

            SurfaceComposerClientTransaction(const SurfaceComposerClientTransaction &) = delete;
            SurfaceComposerClientTransaction &operator=(const SurfaceComposerClientTransaction &) = delete;

            void SetLayer(StrongPointer<void> &surfaceControl, int32_t z) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__SetLayer != nullptr)
                    fn.SurfaceComposerClient__Transaction__SetLayer(data, surfaceControl, z);
            }

            void SetTrustedOverlay(StrongPointer<void> &surfaceControl, bool isTrustedOverlay) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__SetTrustedOverlay != nullptr)
                    fn.SurfaceComposerClient__Transaction__SetTrustedOverlay(data, surfaceControl, isTrustedOverlay);
            }

            void SetLayerStack(StrongPointer<void> &surfaceControl, uint32_t layerStack) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__SetLayerStack != nullptr)
                    fn.SurfaceComposerClient__Transaction__SetLayerStack(data, surfaceControl, layerStack);
            }

            void Show(StrongPointer<void> &surfaceControl) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__Show != nullptr)
                    fn.SurfaceComposerClient__Transaction__Show(data, surfaceControl);
            }

            void Hide(StrongPointer<void> &surfaceControl) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__Hide != nullptr)
                    fn.SurfaceComposerClient__Transaction__Hide(data, surfaceControl);
            }

            void Reparent(StrongPointer<void> &surfaceControl, StrongPointer<void> &newParentHandle) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__Reparent != nullptr)
                    fn.SurfaceComposerClient__Transaction__Reparent(data, surfaceControl, newParentHandle);
            }

            void SetMatrix(StrongPointer<void> &surfaceControl, float dsdx, float dtdx, float dtdy, float dsdy) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__SetMatrix != nullptr)
                    fn.SurfaceComposerClient__Transaction__SetMatrix(data, surfaceControl, dsdx, dtdx, dtdy, dsdy);
            }

            void SetPosition(StrongPointer<void> &surfaceControl, float x, float y) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__SetPosition != nullptr)
                    fn.SurfaceComposerClient__Transaction__SetPosition(data, surfaceControl, x, y);
            }

            void SetAlpha(StrongPointer<void> &surfaceControl, float alpha) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__SetAlpha != nullptr)
                    fn.SurfaceComposerClient__Transaction__SetAlpha(data, surfaceControl, alpha);
            }

            void SetCrop(StrongPointer<void> &surfaceControl, const ui::Rect &crop) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__SetCrop != nullptr)
                    fn.SurfaceComposerClient__Transaction__SetCrop(data, surfaceControl, crop);
            }

            void SetCornerRadius(StrongPointer<void> &surfaceControl, float cornerRadius) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__SetCornerRadius != nullptr)
                    fn.SurfaceComposerClient__Transaction__SetCornerRadius(data, surfaceControl, cornerRadius);
            }

            int32_t Apply(bool synchronous, bool oneWay) {
                auto &fn = Functionals::GetInstance();
                if (fn.SurfaceComposerClient__Transaction__Apply == nullptr) return -1;
                if (12 >= fn.systemVersion) {
                    auto p = reinterpret_cast<int32_t (*)(void *, bool)>(fn.SurfaceComposerClient__Transaction__Apply);
                    return p(data, synchronous);
                }
                return fn.SurfaceComposerClient__Transaction__Apply(data, synchronous, oneWay);
            }
        };

        struct SurfaceComposerClient {
            char data[1024]{};
            bool initialized = false;

            struct ManagedMirrorSurfacePair {
                void *mirror = nullptr;
                void *root = nullptr;

                ManagedMirrorSurfacePair(void *mirror_, void *root_) : mirror(mirror_), root(root_) {}
                ManagedMirrorSurfacePair(const ManagedMirrorSurfacePair &) = delete;
                ManagedMirrorSurfacePair &operator=(const ManagedMirrorSurfacePair &) = delete;

                ~ManagedMirrorSurfacePair() {
                    auto &fn = Functionals::GetInstance();
                    SurfaceControl fakeSurface;
                    if (mirror) {
                        if (fn.SurfaceControl__DisConnect) fn.SurfaceControl__DisConnect(mirror);
                        if (fn.RefBase__DecStrong)         fn.RefBase__DecStrong(mirror, fakeSurface.data);
                    }
                    if (root) {
                        if (fn.SurfaceControl__DisConnect) fn.SurfaceControl__DisConnect(root);
                        if (fn.RefBase__DecStrong)         fn.RefBase__DecStrong(root, fakeSurface.data);
                    }
                }
            };

            static std::vector<std::unique_ptr<ManagedMirrorSurfacePair>> &ManagedMirrorSurfacePairs() {
                static std::vector<std::unique_ptr<ManagedMirrorSurfacePair>> pairs;
                return pairs;
            }

            static void ClearManagedMirrorSurfacePairs() {
                ManagedMirrorSurfacePairs().clear();
            }

            SurfaceComposerClient() {
                auto &fn = Functionals::GetInstance();
                // 关键：composerClientUsable 来自 dlsym 检查。OEM ROM 缺符号时不再尝试构造，
                // 避免 Functionals 自身在 PC=0 处崩溃（用户 tombstone 即此点）。
                if (!fn.composerClientUsable) {
                    SURFACE_LOG_ERROR("SurfaceComposerClient unusable on this ROM, fall back gracefully");
                    return;
                }
                fn.SurfaceComposerClient__Constructor(data);
                fn.RefBase__IncStrong(data, this);
                initialized = true;
            }

            SurfaceControl CreateSurface(const char *name, int32_t width, int32_t height,
                                         uint32_t windowFlags = 0, bool skipScrenshot = false) {
                auto &fn = Functionals::GetInstance();
                if (!initialized) {
                    return {};
                }
                // 关键：根据 systemVersion 选择对应 CreateSurface 变体；任一指针缺失立即降级。
                const auto sysver = fn.systemVersion;
                const bool useAnd9 = (sysver == 9);
                if (useAnd9) {
                    if (fn.SurfaceComposerClient__CreateSurface_and9 == nullptr) {
                        SURFACE_LOG_ERROR("CreateSurface_and9 unresolved, skip");
                        return {};
                    }
                } else {
                    if (fn.SurfaceComposerClient__CreateSurface == nullptr) {
                        SURFACE_LOG_ERROR("CreateSurface unresolved (sysver=%zu), skip", sysver);
                        return {};
                    }
                }

                static void *fakeParentHandle = nullptr;
                fakeParentHandle = nullptr;
                void *parentHandle = (sysver >= 12) ? &fakeParentHandle : nullptr;

                String8 windowName(name);
                LayerMetadata layerMetadata{};
                if (skipScrenshot && (sysver == 10 || sysver == 11)) {
                    layerMetadata.setInt32(2u, 441731);
                }
                uint32_t flags = windowFlags;
                if (skipScrenshot && sysver >= 12) {
                    flags |= 0x40; // eSkipScreenshot
                }

                StrongPointer<void> result{};
                if (useAnd9) {
                    int32_t windowType = skipScrenshot ? 441731 : -1;
                    int32_t ownerUid = -1;
                    result = fn.SurfaceComposerClient__CreateSurface_and9(
                        data, windowName, width, height, 1, flags, parentHandle, windowType, ownerUid);
                } else {
                    result = fn.SurfaceComposerClient__CreateSurface(
                        data, windowName, width, height, 1, flags, parentHandle, layerMetadata, nullptr);
                }

                if (result.get() == nullptr) {
                    SURFACE_LOG_ERROR("Failed to create surface: %s", name ? name : "(null)");
                    return {};
                }

                if (sysver >= 12) {
                    SurfaceComposerClientTransaction transaction;
                    transaction.SetTrustedOverlay(result, true);
                    transaction.SetLayer(result, INT_MAX);
                    transaction.Apply(false, true);
                }

                return SurfaceControl{result.get(), width, height, skipScrenshot, name ? name : ""};
            }

            bool GetDisplayInfo(ui::DisplayState *displayInfo) {
                auto &fn = Functionals::GetInstance();
                if (!initialized || displayInfo == nullptr) return false;

                static StrongPointer<void> defaultDisplay{};
                if (defaultDisplay.get() == nullptr) {
                    if (fn.systemVersion <= 9) {
                        if (fn.SurfaceComposerClient__GetBuiltInDisplay == nullptr) return false;
                        defaultDisplay = fn.SurfaceComposerClient__GetBuiltInDisplay(ui::DisplayType::DisplayIdMain);
                    } else if (fn.systemVersion < 14) {
                        if (fn.SurfaceComposerClient__GetInternalDisplayToken == nullptr) return false;
                        defaultDisplay = fn.SurfaceComposerClient__GetInternalDisplayToken();
                    } else {
                        if (fn.SurfaceComposerClient__GetPhysicalDisplayIds == nullptr ||
                            fn.SurfaceComposerClient__GetPhysicalDisplayToken == nullptr) {
                            return false;
                        }
                        auto ids = fn.SurfaceComposerClient__GetPhysicalDisplayIds();
                        if (ids.empty()) return false;
                        defaultDisplay = fn.SurfaceComposerClient__GetPhysicalDisplayToken(ids[0]);
                    }
                }

                if (defaultDisplay.get() == nullptr) return false;

                if (fn.systemVersion >= 11) {
                    if (fn.SurfaceComposerClient__GetDisplayState == nullptr) return false;
                    return 0 == fn.SurfaceComposerClient__GetDisplayState(defaultDisplay, displayInfo);
                }
                if (fn.SurfaceComposerClient__GetDisplayInfo == nullptr) return false;
                ui::DisplayInfo realInfo{};
                if (0 != fn.SurfaceComposerClient__GetDisplayInfo(defaultDisplay, &realInfo)) return false;
                displayInfo->layerStackSpaceRect.width = realInfo.w;
                displayInfo->layerStackSpaceRect.height = realInfo.h;
                displayInfo->orientation = static_cast<ui::Rotation>(realInfo.orientation);
                return true;
            }

            SurfaceControl MirrorSurface(SurfaceControl &surface, uint32_t layerStack, bool skipScrenshot = false) {
                auto &fn = Functionals::GetInstance();
                if (!initialized || surface.data == nullptr) return {};
                if (fn.systemVersion < 13) return {};
                if (fn.SurfaceComposerClient__MirrorSurface == nullptr &&
                    fn.SurfaceComposerClient__MirrorSurface2 == nullptr) return {};
                if (fn.SurfaceComposerClient__Transaction__SetLayerStack == nullptr ||
                    fn.SurfaceComposerClient__Transaction__Reparent == nullptr) {
                    return {};
                }

                StrongPointer<void> mirrorSurface{};
                if (fn.SurfaceComposerClient__MirrorSurface != nullptr) {
                    mirrorSurface = fn.SurfaceComposerClient__MirrorSurface(data, surface.data);
                } else {
                    mirrorSurface = fn.SurfaceComposerClient__MirrorSurface2(data, surface.data, nullptr);
                }
                if (mirrorSurface.get() == nullptr) return {};

                int32_t width = -1, height = -1;
                ui::DisplayState displayInfo{};
                if (GetDisplayInfo(&displayInfo)) {
                    width = displayInfo.layerStackSpaceRect.width;
                    height = displayInfo.layerStackSpaceRect.height;
                }

                auto mirrorRootName = "MirrorRoot@" + std::to_string(layerStack);
                auto mirrorRootSurface = CreateSurface(mirrorRootName.c_str(), width, height, 0x00004000u, skipScrenshot);
                if (mirrorRootSurface.data == nullptr) {
                    // mirror 创建成功但 root 失败 → 主动释放 mirror，避免泄漏 SurfaceControl 引用
                    if (fn.SurfaceControl__DisConnect) fn.SurfaceControl__DisConnect(mirrorSurface.get());
                    SurfaceControl fakeSurface;
                    if (fn.RefBase__DecStrong) fn.RefBase__DecStrong(mirrorSurface.get(), fakeSurface.data);
                    return {};
                }

                static SurfaceComposerClientTransaction transaction;
                StrongPointer<void> rootPtr{};
                rootPtr.pointer = mirrorRootSurface.data;
                StrongPointer<void> mirrorPtr{};
                mirrorPtr.pointer = mirrorSurface.get();

                transaction.SetLayer(rootPtr, INT_MAX);
                transaction.SetLayerStack(rootPtr, layerStack);
                transaction.Apply(false, true);

                transaction.SetLayerStack(mirrorPtr, layerStack);
                transaction.Show(mirrorPtr);
                transaction.Reparent(mirrorPtr, rootPtr);
                transaction.Apply(false, true);

                ManagedMirrorSurfacePairs().emplace_back(
                    std::make_unique<ManagedMirrorSurfacePair>(mirrorSurface.get(), mirrorRootSurface.data));

                return SurfaceControl{mirrorSurface.get(), surface.width, surface.height, false, "Mirror@" + surface.name};
            }

            void ZoomSurface(SurfaceControl &surface, float scaleX, float scaleY, uint32_t orientation, bool offset) {
                auto &fn = Functionals::GetInstance();
                if (!initialized || surface.data == nullptr) return;
                if (fn.SurfaceComposerClient__Transaction__SetMatrix == nullptr) return;

                static SurfaceComposerClientTransaction transaction;
                StrongPointer<void> sp{};
                sp.pointer = surface.data;

                float dsdx, dtdx, dtdy, dsdy;
                if (fn.systemVersion >= 14 && offset) {
                    switch (orientation) {
                    case 0:
                        dsdx = scaleX; dtdx = 0.0f; dtdy = 0.0f;     dsdy = scaleY; break;
                    case 1:
                        dsdx = 0.0f;   dtdx = scaleY; dtdy = -scaleX; dsdy = 0.0f;  break;
                    case 2:
                        dsdx = -scaleX; dtdx = 0.0f; dtdy = 0.0f;    dsdy = -scaleY; break;
                    case 3:
                        dsdx = 0.0f;   dtdx = -scaleY; dtdy = scaleX; dsdy = 0.0f;  break;
                    default:
                        dsdx = scaleX; dtdx = 0.0f; dtdy = 0.0f;     dsdy = scaleY; break;
                    }
                } else {
                    dsdx = scaleX; dtdx = 0.0f; dtdy = 0.0f; dsdy = scaleY;
                }

                transaction.SetMatrix(sp, dsdx, dtdx, dtdy, dsdy);
                transaction.Apply(false, true);
            }
        };

        struct DumpDisplayInfo {
            std::string uniqueId;
            uint32_t currentLayerStack = 0;
            int32_t orientation = 0;
            std::string type;
            struct {
                int32_t left;
                int32_t top;
                int32_t right;
                int32_t bottom;
            } currentLayerStackRect{};

            static bool ParseInt32(const std::string_view &value, int32_t &out) {
                if (value.empty()) return false;
                std::string copy{value.begin(), value.end()};
                char *end = nullptr;
                errno = 0;
                long parsed = std::strtol(copy.c_str(), &end, 10);
                if (errno != 0 || end == copy.c_str() || parsed < INT_MIN || parsed > INT_MAX) return false;
                out = static_cast<int32_t>(parsed);
                return true;
            }

            static bool ParseUInt32(const std::string_view &value, uint32_t &out) {
                if (value.empty()) return false;
                std::string copy{value.begin(), value.end()};
                char *end = nullptr;
                errno = 0;
                unsigned long parsed = std::strtoul(copy.c_str(), &end, 10);
                if (errno != 0 || end == copy.c_str() || parsed > UINT_MAX) return false;
                out = static_cast<uint32_t>(parsed);
                return true;
            }

            static bool MakeFromRawDumpInfo(const std::string_view &uniqueId,
                                            const std::string_view &currentLayerStack,
                                            const std::string_view &currentLayerStackRect,
                                            const std::string_view &orientation,
                                            const std::string_view &type,
                                            DumpDisplayInfo &result) {
                DumpDisplayInfo parsed{};
                parsed.uniqueId = std::string{uniqueId.begin(), uniqueId.end()};
                if (!ParseUInt32(currentLayerStack, parsed.currentLayerStack)) return false;
                if (!orientation.empty() && !ParseInt32(orientation, parsed.orientation)) return false;
                parsed.type = std::string{type.begin(), type.end()};

                auto openPos = currentLayerStackRect.find("(");
                if (openPos == std::string_view::npos) return false;
                auto leftPos = openPos + 1;
                auto topPos = currentLayerStackRect.find(", ", leftPos);
                if (topPos == std::string_view::npos || topPos <= leftPos) return false;
                auto rightPos = currentLayerStackRect.find(" - ", topPos + 2);
                if (rightPos == std::string_view::npos || rightPos <= topPos + 2) return false;
                auto bottomPos = currentLayerStackRect.find(", ", rightPos + 3);
                if (bottomPos == std::string_view::npos || bottomPos <= rightPos + 3) return false;
                auto endPos = currentLayerStackRect.find(")", bottomPos + 2);
                if (endPos == std::string_view::npos || endPos <= bottomPos + 2) return false;

                if (!ParseInt32(currentLayerStackRect.substr(leftPos, topPos - leftPos), parsed.currentLayerStackRect.left) ||
                    !ParseInt32(currentLayerStackRect.substr(topPos + 2, rightPos - topPos - 2), parsed.currentLayerStackRect.top) ||
                    !ParseInt32(currentLayerStackRect.substr(rightPos + 3, bottomPos - rightPos - 3), parsed.currentLayerStackRect.right) ||
                    !ParseInt32(currentLayerStackRect.substr(bottomPos + 2, endPos - bottomPos - 2), parsed.currentLayerStackRect.bottom)) {
                    return false;
                }

                result = std::move(parsed);
                return true;
            }
        };

        inline std::vector<DumpDisplayInfo> ParseDumpDisplayInfo(const std::string_view &dump) {
            constexpr auto Sub = [](const std::string_view &str, std::string_view start, std::string_view end, size_t offset) -> std::string_view {
                auto s = str.find(start, offset);
                if (s == std::string_view::npos) return {};
                auto e = str.find(end, s + start.size());
                if (e == std::string_view::npos) return {};
                return str.substr(s + start.size(), e - s - start.size());
            };

            std::vector<DumpDisplayInfo> result;
            size_t it = std::string_view::npos;
            while ((it = dump.find("DisplayDeviceInfo", it + 1)) != std::string_view::npos) {
                auto type = Sub(dump, "type ", ",", it);
                auto uniqueId = Sub(dump, "uniqueId=\"", "\"", it);
                auto currentLayerStack = Sub(dump, "mCurrentLayerStack=", "\n", it);
                auto currentLayerStackRect = Sub(dump, "mCurrentLayerStackRect=", "\n", it);
                auto orientation = Sub(dump, "mCurrentOrientation=", "\n", it);

                if (currentLayerStack == "-1") continue;
                if (uniqueId.empty() || currentLayerStack.empty()) continue;

                DumpDisplayInfo parsed{};
                if (!DumpDisplayInfo::MakeFromRawDumpInfo(
                        uniqueId, currentLayerStack, currentLayerStackRect, orientation, type, parsed)) {
                    continue;
                }
                result.push_back(std::move(parsed));
            }
            return result;
        }

    } // namespace detail

    class ANativeWindowCreator {
    public:
        struct DisplayInfo {
            int32_t orientation;
            int32_t width;
            int32_t height;
        };

        static detail::SurfaceComposerClient &GetComposerInstance() {
            static detail::SurfaceComposerClient surfaceComposerClient;
            return surfaceComposerClient;
        }

        static DisplayInfo GetDisplayInfo() {
            auto &composer = GetComposerInstance();
            detail::ui::DisplayState displayInfo{};
            if (!composer.GetDisplayInfo(&displayInfo)) return {};

            DisplayInfo local{0, 0, 0};
            int32_t orientation = static_cast<int32_t>(displayInfo.orientation);
            int32_t abs_x = (displayInfo.layerStackSpaceRect.width > displayInfo.layerStackSpaceRect.height)
                                ? displayInfo.layerStackSpaceRect.width
                                : displayInfo.layerStackSpaceRect.height;
            int32_t abs_y = (displayInfo.layerStackSpaceRect.width < displayInfo.layerStackSpaceRect.height)
                                ? displayInfo.layerStackSpaceRect.width
                                : displayInfo.layerStackSpaceRect.height;
            if (orientation == 1 || orientation == 3) {
                local.width = abs_x;
                local.height = abs_y;
            } else {
                local.width = abs_y;
                local.height = abs_x;
            }
            local.orientation = orientation;
            return local;
        }

        static ANativeWindow *Create(const char *name, int32_t width = -1, int32_t height = -1,
                                     bool skipScrenshot_ = false,
                                     float preferredFrameRate = 0.0f) {
            auto &composer = GetComposerInstance();

            if (width == -1 || height == -1) {
                detail::ui::DisplayState displayInfo{};
                if (composer.GetDisplayInfo(&displayInfo)) {
                    width = displayInfo.layerStackSpaceRect.width;
                    height = displayInfo.layerStackSpaceRect.height;
                }
            }

            auto surfaceControl = composer.CreateSurface(name, width, height, 0, skipScrenshot_);
            if (surfaceControl.data == nullptr) {
                SURFACE_LOG_ERROR("Failed to create surface control for: %s", name ? name : "(null)");
                return nullptr;
            }

            auto nativeWindow = reinterpret_cast<ANativeWindow *>(surfaceControl.GetSurface());
            if (nativeWindow == nullptr) {
                SURFACE_LOG_ERROR("Failed to get native window from surface control");
                return nullptr;
            }

            // Start without a hard-coded refresh-rate vote. The render loop updates the vote
            // after resolving the current menu/drawable/configured pacing state.
            if (preferredFrameRate > 0.0f) {
                SetFrameRate(nativeWindow, preferredFrameRate);
            }

            m_cachedSurfaceControl.emplace(nativeWindow, std::move(surfaceControl));
            return nativeWindow;
        }

        static bool SetFrameRate(ANativeWindow *nativeWindow, float preferredFrameRate) {
            if (nativeWindow == nullptr || !std::isfinite(preferredFrameRate) ||
                preferredFrameRate < 0.0f) {
                return false;
            }

            const auto now = std::chrono::steady_clock::now();
            auto cached = m_lastFrameRateVotes.find(nativeWindow);
            if (cached != m_lastFrameRateVotes.end()) {
                float delta = cached->second.rate - preferredFrameRate;
                if (delta < 0.0f) delta = -delta;
                if (delta < 0.5f) {
                    if (cached->second.applied) return true;
                    // A transient SurfaceFlinger/OEM rejection must not disable the vote for
                    // the entire Surface lifetime, but retrying every frame is hot work.
                    if (now - cached->second.lastAttempt < std::chrono::seconds(2)) {
                        return false;
                    }
                }
            }

            // Cache attempts as well as successful votes. Some OEMs reject particular rates;
            // retrying the same rejected value every render tick would itself become hot work.
            auto& vote = m_lastFrameRateVotes[nativeWindow];
            vote.rate = preferredFrameRate;
            vote.applied = false;
            vote.lastAttempt = now;

            // Android 10 and below do not export this API. Resolve once and silently keep the
            // platform default there. compatibility=0 is FRAME_RATE_COMPATIBILITY_DEFAULT.
            using SetFrameRateFn = int (*)(ANativeWindow *, float, int8_t);
            static const SetFrameRateFn setFrameRate = reinterpret_cast<SetFrameRateFn>(
                dlsym(RTLD_DEFAULT, "ANativeWindow_setFrameRate"));
            if (setFrameRate == nullptr) return false;

            if (setFrameRate(nativeWindow, preferredFrameRate, /*compatibility=*/0) != 0) {
                return false;
            }
            vote.applied = true;
            return true;
        }

        static void Destroy(ANativeWindow *nativeWindow) {
            if (nativeWindow == nullptr) return;
            auto it = m_cachedSurfaceControl.find(nativeWindow);
            if (it == m_cachedSurfaceControl.end()) return;

            it->second.DestroySurface(reinterpret_cast<detail::Surface *>(nativeWindow));
            m_cachedSurfaceControl.erase(it);
            m_lastFrameRateVotes.erase(nativeWindow);

            if (m_cachedSurfaceControl.empty()) {
                ClearAllMirrorSurfaces();
            }
        }

        // ===== overlay-level setters：每次都先确认对应 Transaction setter 已解析 =====

        static bool SetLayer(ANativeWindow *nativeWindow, int32_t z) {
            auto &fn = detail::Functionals::GetInstance();
            if (nativeWindow == nullptr || fn.SurfaceComposerClient__Transaction__SetLayer == nullptr) return false;
            auto it = m_cachedSurfaceControl.find(nativeWindow);
            if (it == m_cachedSurfaceControl.end() || it->second.data == nullptr) return false;
            detail::StrongPointer<void> sp{};
            sp.pointer = it->second.data;
            detail::SurfaceComposerClientTransaction tx;
            tx.SetLayer(sp, z);
            return tx.Apply(false, true) == 0;
        }

        static bool SetPosition(ANativeWindow *nativeWindow, float x, float y) {
            auto &fn = detail::Functionals::GetInstance();
            if (nativeWindow == nullptr || fn.SurfaceComposerClient__Transaction__SetPosition == nullptr) return false;
            auto it = m_cachedSurfaceControl.find(nativeWindow);
            if (it == m_cachedSurfaceControl.end() || it->second.data == nullptr) return false;
            detail::StrongPointer<void> sp{};
            sp.pointer = it->second.data;
            detail::SurfaceComposerClientTransaction tx;
            tx.SetPosition(sp, x, y);
            return tx.Apply(false, true) == 0;
        }

        static bool SetAlpha(ANativeWindow *nativeWindow, float alpha) {
            auto &fn = detail::Functionals::GetInstance();
            if (nativeWindow == nullptr || fn.SurfaceComposerClient__Transaction__SetAlpha == nullptr) return false;
            auto it = m_cachedSurfaceControl.find(nativeWindow);
            if (it == m_cachedSurfaceControl.end() || it->second.data == nullptr) return false;
            detail::StrongPointer<void> sp{};
            sp.pointer = it->second.data;
            detail::SurfaceComposerClientTransaction tx;
            tx.SetAlpha(sp, alpha);
            return tx.Apply(false, true) == 0;
        }

        static bool SetCrop(ANativeWindow *nativeWindow, int32_t left, int32_t top, int32_t right, int32_t bottom) {
            auto &fn = detail::Functionals::GetInstance();
            if (nativeWindow == nullptr || fn.SurfaceComposerClient__Transaction__SetCrop == nullptr) return false;
            auto it = m_cachedSurfaceControl.find(nativeWindow);
            if (it == m_cachedSurfaceControl.end() || it->second.data == nullptr) return false;
            detail::ui::Rect crop{left, top, right, bottom};
            detail::StrongPointer<void> sp{};
            sp.pointer = it->second.data;
            detail::SurfaceComposerClientTransaction tx;
            tx.SetCrop(sp, crop);
            return tx.Apply(false, true) == 0;
        }

        static bool SetCornerRadius(ANativeWindow *nativeWindow, float cornerRadius) {
            auto &fn = detail::Functionals::GetInstance();
            if (nativeWindow == nullptr || fn.SurfaceComposerClient__Transaction__SetCornerRadius == nullptr) return false;
            auto it = m_cachedSurfaceControl.find(nativeWindow);
            if (it == m_cachedSurfaceControl.end() || it->second.data == nullptr) return false;
            detail::StrongPointer<void> sp{};
            sp.pointer = it->second.data;
            detail::SurfaceComposerClientTransaction tx;
            tx.SetCornerRadius(sp, cornerRadius);
            return tx.Apply(false, true) == 0;
        }

        // ===== Mirror display 集成（保持旧版多屏镜像 / 缩放 / 位置行为）=====

        static std::unordered_map<uint32_t, detail::SurfaceControl> &GetNumericLayerStackMirrorSurfaces() {
            static std::unordered_map<uint32_t, detail::SurfaceControl> cache;
            return cache;
        }
        static std::unordered_map<uint32_t, bool> &GetNumericLayerStackIsOffsetCache() {
            static std::unordered_map<uint32_t, bool> cache;
            return cache;
        }
        static std::unordered_set<uint32_t> &GetNumericLayerStackScaleCache() {
            static std::unordered_set<uint32_t> cache;
            return cache;
        }
        static std::unordered_set<uint32_t> &GetNumericLayerStackPositionCache() {
            static std::unordered_set<uint32_t> cache;
            return cache;
        }

        static void ClearProcessMirrorDisplayCaches() {
            auto &scan = GetMirrorDisplayScan();
            {
                std::lock_guard<std::mutex> lock(scan.mutex);
                ++scan.generation;
                scan.requested = false;
                scan.ready = false;
                scan.result.clear();
                // 已运行的扫描保持占位，完成时按 generation 丢弃，避免重叠 dumpsys。
                scan.pending = scan.running;
            }
            GetNumericLayerStackMirrorSurfaces().clear();
            GetNumericLayerStackIsOffsetCache().clear();
            GetNumericLayerStackScaleCache().clear();
            GetNumericLayerStackPositionCache().clear();
            detail::SurfaceComposerClient::ClearManagedMirrorSurfacePairs();
        }

        // `dumpsys display` 的 popen、binder dump 与解析在后台执行，避免同步阻塞调用线程。
        // 调用线程只发起扫描、消费结果；所有 SurfaceFlinger 事务仍在调用线程执行。
        // 保持 2/5 秒扫描周期，结果在完成后的某一帧消费；实际帧时序与性能需设备验证。
        // 进程以 _exit 结束，worker 不需要 join。
        struct MirrorDisplayScan {
            std::mutex mutex;
            std::condition_variable cv;
            bool started = false;
            bool pending = false;    // 已发起、结果尚未被调用线程消费。
            bool requested = false;  // worker 待处理请求。
            bool running = false;    // worker 正在执行扫描，清理缓存时仍需防重入。
            bool ready = false;      // result 可消费。
            uint64_t generation = 0; // 清理缓存使旧生命周期的请求/结果失效。
            std::vector<detail::DumpDisplayInfo> result;
        };

        static MirrorDisplayScan &GetMirrorDisplayScan() {
            static MirrorDisplayScan *scan = new MirrorDisplayScan();  // 故意不析构:进程 _exit。
            return *scan;
        }

        static std::vector<detail::DumpDisplayInfo> RunDumpsysDisplayScan() {
            auto pipe = popen("dumpsys display", "r");
            if (!pipe) return {};
            char buffer[512]{};
            std::string dumpResult;
            while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
                dumpResult += buffer;
            }
            pclose(pipe);
            return detail::ParseDumpDisplayInfo(dumpResult);
        }

        static void MirrorDisplayScanWorker(MirrorDisplayScan *scan) {
            pthread_setname_np(pthread_self(), "TitanMirrorScan");
            for (;;) {
                uint64_t generation = 0;
                {
                    std::unique_lock<std::mutex> lock(scan->mutex);
                    scan->cv.wait(lock, [scan] { return scan->requested; });
                    scan->requested = false;
                    scan->running = true;
                    generation = scan->generation;
                }
                std::vector<detail::DumpDisplayInfo> infos = RunDumpsysDisplayScan();
                std::lock_guard<std::mutex> lock(scan->mutex);
                scan->running = false;
                if (generation != scan->generation) {
                    scan->pending = false;
                    continue;
                }
                scan->result = std::move(infos);
                scan->ready = true;
            }
        }

        // 周期性扫描 dumpsys display 输出，为每个新出现的 layerStack 创建/维护镜像 surface。
        // 行为与旧版保持一致；区别在于：所有底层 SurfaceFlinger 入口现在都先做 nullptr check。
        static void ProcessMirrorDisplay(bool skipScrenshot = false) {
            auto &fn = detail::Functionals::GetInstance();
            if (fn.systemVersion < 13) return;
            // mirrorSurface 入口未导出（OEM ROM）→ 直接跳过，避免无意义的 popen + 解析。
            if (fn.SurfaceComposerClient__MirrorSurface == nullptr &&
                fn.SurfaceComposerClient__MirrorSurface2 == nullptr) return;

            auto &cachedMirror = GetNumericLayerStackMirrorSurfaces();
            auto &cachedOffset = GetNumericLayerStackIsOffsetCache();
            auto &cachedScale = GetNumericLayerStackScaleCache();
            auto &cachedPos = GetNumericLayerStackPositionCache();

            static std::chrono::steady_clock::time_point lastTime{};
            auto &scan = GetMirrorDisplayScan();
            std::vector<detail::DumpDisplayInfo> dumpInfos;
            bool haveResult = false;
            {
                std::lock_guard<std::mutex> lock(scan.mutex);
                if (scan.ready) {
                    dumpInfos = std::move(scan.result);
                    scan.result.clear();
                    scan.ready = false;
                    scan.pending = false;
                    haveResult = true;
                }
            }
            if (!haveResult) {
                // 节流与旧版同一时基:lastTime 记在发起扫描那一刻(旧版是扫描开始那一刻)。
                const auto now = std::chrono::steady_clock::now();
                const auto interval = cachedMirror.empty() ? std::chrono::seconds(2) : std::chrono::seconds(5);
                if (now - lastTime < interval) return;
                std::lock_guard<std::mutex> lock(scan.mutex);
                if (scan.pending) return;  // 上一轮还在扫,不叠加请求。
                if (!scan.started) {
                    scan.started = true;
                    std::thread(MirrorDisplayScanWorker, &scan).detach();
                }
                scan.pending = true;
                scan.requested = true;
                lastTime = now;
                scan.cv.notify_one();
                return;
            }
            if (dumpInfos.empty()) return;

            std::unordered_set<uint32_t> activeLayerStacks;
            static int32_t builtinDisplayWidth = -1;
            static int32_t builtinDisplayHeight = -1;
            static int32_t builtinDisplayOrientation = 0;
            static int32_t lastScaleOrientation = -1;
            static int32_t lastPositionOrientation = -1;

            for (auto &info : dumpInfos) {
                activeLayerStacks.emplace(info.currentLayerStack);

                if (info.currentLayerStack == 0) {
                    builtinDisplayOrientation = info.orientation;
                    if (info.orientation == 1 || info.orientation == 3) {
                        builtinDisplayWidth = info.currentLayerStackRect.bottom;
                        builtinDisplayHeight = info.currentLayerStackRect.right;
                    } else {
                        builtinDisplayWidth = info.currentLayerStackRect.right;
                        builtinDisplayHeight = info.currentLayerStackRect.bottom;
                    }
                    continue; // 主屏不需要镜像自己
                }

                int32_t surfaceW = info.currentLayerStackRect.bottom < info.currentLayerStackRect.right
                                       ? info.currentLayerStackRect.bottom : info.currentLayerStackRect.right;
                int32_t surfaceH = info.currentLayerStackRect.bottom > info.currentLayerStackRect.right
                                       ? info.currentLayerStackRect.bottom : info.currentLayerStackRect.right;

                bool offset = false;
                auto offsetIt = cachedOffset.find(info.currentLayerStack);
                if (offsetIt == cachedOffset.end()) {
                    if (builtinDisplayOrientation == 1 || builtinDisplayOrientation == 3) {
                        bool isOffset = surfaceH != info.currentLayerStackRect.right;
                        cachedOffset.emplace(info.currentLayerStack, isOffset);
                        offset = isOffset;
                    }
                } else {
                    offset = offsetIt->second;
                }

                if (cachedMirror.find(info.currentLayerStack) == cachedMirror.end()) {
                    detail::SurfaceControl *selected = nullptr;
                    for (auto &kv : m_cachedSurfaceControl) {
                        auto &sc = kv.second;
                        if (!sc.EligibleForMirror()) continue;
                        if (!selected) selected = &sc;
                        if (sc.name == "AImGui") { // 优先把主 overlay mirror 过去
                            selected = &sc;
                            break;
                        }
                    }
                    if (selected) {
                        auto mirrorLayer = GetComposerInstance().MirrorSurface(*selected, info.currentLayerStack, skipScrenshot);
                        if (mirrorLayer.data) {
                            cachedMirror.emplace(info.currentLayerStack, std::move(mirrorLayer));
                        }
                    }
                }

                if (builtinDisplayWidth > 0 && builtinDisplayHeight > 0) {
                    auto mirrorIt = cachedMirror.find(info.currentLayerStack);
                    if (mirrorIt != cachedMirror.end() && mirrorIt->second.data) {
                        if (cachedScale.find(info.currentLayerStack) == cachedScale.end() ||
                            lastScaleOrientation != builtinDisplayOrientation) {
                            float scaleX = static_cast<float>(surfaceW) / builtinDisplayWidth;
                            float scaleY = static_cast<float>(surfaceH) / builtinDisplayHeight;
                            if (scaleY < scaleX) scaleX = scaleY;
                            else                  scaleY = scaleX;
                            GetComposerInstance().ZoomSurface(mirrorIt->second, scaleX, scaleY,
                                                              static_cast<uint32_t>(builtinDisplayOrientation), offset);
                            cachedScale.emplace(info.currentLayerStack);
                            lastScaleOrientation = builtinDisplayOrientation;
                        }

                        if (lastPositionOrientation != builtinDisplayOrientation ||
                            cachedPos.find(info.currentLayerStack) == cachedPos.end()) {
                            static detail::SurfaceComposerClientTransaction transaction;
                            detail::StrongPointer<void> sp{};
                            sp.pointer = mirrorIt->second.data;

                            float x = 0, y = 0;
                            float scaleX = static_cast<float>(surfaceW) / builtinDisplayWidth;
                            float scaleY = static_cast<float>(surfaceH) / builtinDisplayHeight;
                            int index = 0;
                            if (scaleX <= scaleY) { scaleY = scaleX; index = 1; }
                            else if (scaleY <= scaleX) { scaleX = scaleY; index = 2; }

                            if (fn.systemVersion >= 14 && offset) {
                                switch (builtinDisplayOrientation) {
                                case 0:
                                    if (index == 1) y = (surfaceH - builtinDisplayHeight * scaleY) / 2;
                                    else if (index == 2) x = (surfaceW - builtinDisplayWidth * scaleX) / 2;
                                    break;
                                case 1:
                                    if (index == 1) x = surfaceW - (surfaceW - builtinDisplayWidth * scaleY) / 2;
                                    else if (index == 2) {
                                        x = surfaceW;
                                        y = (surfaceH - builtinDisplayHeight * scaleY) / 2;
                                    }
                                    break;
                                case 2:
                                    if (index == 1) {
                                        x = surfaceW - (surfaceW - builtinDisplayWidth * scaleX) / 2;
                                        y = surfaceH;
                                    } else if (index == 2) {
                                        x = surfaceW;
                                        y = surfaceH - (surfaceH - builtinDisplayHeight * scaleY) / 2;
                                    }
                                    break;
                                case 3:
                                    if (index == 1) {
                                        x = (surfaceW - builtinDisplayWidth * scaleX) / 2;
                                        y = surfaceH;
                                    } else if (index == 2) {
                                        y = builtinDisplayHeight - (surfaceH - builtinDisplayHeight * scaleX) / 2;
                                    }
                                    break;
                                }
                            } else {
                                if (index == 1) {
                                    if (builtinDisplayOrientation == 1 || builtinDisplayOrientation == 3)
                                        x = (surfaceH - builtinDisplayHeight * scaleY) / 2;
                                    else
                                        y = (surfaceH - builtinDisplayHeight * scaleY) / 2;
                                } else if (index == 2) {
                                    if (builtinDisplayOrientation == 1 || builtinDisplayOrientation == 3)
                                        y = (surfaceW - builtinDisplayWidth * scaleX) / 2;
                                    else
                                        x = (surfaceW - builtinDisplayWidth * scaleX) / 2;
                                }
                            }
                            transaction.SetPosition(sp, x, y);
                            transaction.Apply(false, true);
                            cachedPos.emplace(info.currentLayerStack);
                            lastPositionOrientation = builtinDisplayOrientation;
                        }
                    }
                }
            }

            // 已消失的 layerStack：移除对应缓存，触发镜像销毁。
            for (auto it = cachedMirror.begin(); it != cachedMirror.end();) {
                if (activeLayerStacks.find(it->first) == activeLayerStacks.end()) {
                    const uint32_t layerStack = it->first;
                    it = cachedMirror.erase(it);
                    cachedOffset.erase(layerStack);
                    cachedScale.erase(layerStack);
                    cachedPos.erase(layerStack);
                } else {
                    ++it;
                }
            }
        }

        static void EnableAutoMirrorDisplay(bool enable = true) {
            if (enable) ProcessMirrorDisplay();
        }

        static size_t GetCachedSurfaceCount() { return m_cachedSurfaceControl.size(); }

        static size_t GetMirrorSurfaceCount() { return GetNumericLayerStackMirrorSurfaces().size(); }

        static void ClearAllMirrorSurfaces() {
            ClearProcessMirrorDisplayCaches();
            detail::SurfaceComposerClient::ClearManagedMirrorSurfacePairs();
        }

        static void Cleanup() {
            for (auto &kv : m_cachedSurfaceControl) {
                kv.second.DestroySurface(reinterpret_cast<detail::Surface *>(kv.first));
            }
            m_cachedSurfaceControl.clear();
            m_lastFrameRateVotes.clear();
            ClearAllMirrorSurfaces();
        }

    private:
        struct FrameRateVoteState {
            float rate = 0.0f;
            bool applied = false;
            std::chrono::steady_clock::time_point lastAttempt{};
        };

        inline static std::unordered_map<ANativeWindow *, detail::SurfaceControl> m_cachedSurfaceControl;
        inline static std::unordered_map<ANativeWindow *, FrameRateVoteState> m_lastFrameRateVotes;
    };

} // namespace android

#undef ResolveMethod

#endif // !A_NATIVE_WINDOW_CREATOR_H
