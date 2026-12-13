#include <GLES3/gl3.h>
#include <android/native_window.h>
#include <android/log.h>
#include "OpenGLGraphics.h"
#include "imgui_impl_opengl3.h"


#if !defined(EGL_OPENGL_ES3_BIT)
    // 如果 EGL_OPENGL_ES3_BIT 未定义，则编译这部分代码
    #define EGL_OPENGL_ES3_BIT                0x00000040
#endif

bool OpenGLGraphics::Create() {
    const EGLint egl_attributes[] = {EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_RED_SIZE, 8,
                                     EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 16,
                                     EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_SURFACE_TYPE,
                                     EGL_WINDOW_BIT, EGL_NONE};

    m_EglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (m_EglDisplay == EGL_NO_DISPLAY) {
        return false;
    }
    if (!eglInitialize(m_EglDisplay, nullptr, nullptr)) {
        Cleanup();
        return false;
    }
    EGLint num_configs = 0;
    if (!eglChooseConfig(m_EglDisplay, egl_attributes, nullptr, 0, &num_configs) || num_configs <= 0) {
        Cleanup();
        return false;
    }
    if (!eglChooseConfig(m_EglDisplay, egl_attributes, &m_EglConfig, 1, &num_configs)) {
        Cleanup();
        return false;
    }
    m_EglInitialized = true;
    EGLint egl_format;
    if (!eglGetConfigAttrib(m_EglDisplay, m_EglConfig, EGL_NATIVE_VISUAL_ID, &egl_format)) {
        Cleanup();
        return false;
    }
    ANativeWindow_setBuffersGeometry(m_Window, 0, 0, egl_format);

    const EGLint egl_context_attributes[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    m_EglContext = eglCreateContext(m_EglDisplay, m_EglConfig, EGL_NO_CONTEXT,
                                    egl_context_attributes);
    if (m_EglContext == EGL_NO_CONTEXT) {
        Cleanup();
        return false;
    }
    if (!CreateWindowSurface()) {
        Cleanup();
        return false;
    }
    if (!EnsureCurrent()) {
        Cleanup();
        return false;
    }
    eglSwapInterval(m_EglDisplay, 0);
    glViewport(0, 0, (GLsizei)m_Width, (GLsizei)m_Height);
    glClearColor(0.0, 0.0, 0.0, 0.0);
    return true;
}

void OpenGLGraphics::Setup() {
    ImGui_ImplOpenGL3_Init("#version 300 es");
}

bool OpenGLGraphics::PrepareFrame(bool resize) {
    if (!EnsureCurrent()) {
        return false;
    }
    if (resize) {
        EGLint surface_w = 0;
        EGLint surface_h = 0;
        if (eglQuerySurface(m_EglDisplay, m_EglSurface, EGL_WIDTH, &surface_w) &&
            eglQuerySurface(m_EglDisplay, m_EglSurface, EGL_HEIGHT, &surface_h) &&
            surface_w > 0 && surface_h > 0) {
            m_Width = (float)surface_w;
            m_Height = (float)surface_h;
            glViewport(0, 0, surface_w, surface_h);
        } else {
            const EGLint err = eglGetError();
            __android_log_print(ANDROID_LOG_WARN, "TitanSurface",
                                "eglQuerySurface failed in PrepareFrame err=0x%x", err);
            if (!RecoverFromEglError(err)) {
                RequestRecreate();
                return false;
            }
        }
    }
    ImGui_ImplOpenGL3_NewFrame();
    return true;
}

bool OpenGLGraphics::Render(ImDrawData *drawData) {
    if (!EnsureCurrent()) {
        return false;
    }
    glClear(GL_COLOR_BUFFER_BIT);
    if (drawData != nullptr) {
        ImGui_ImplOpenGL3_RenderDrawData(drawData);
    }
    // 菜单面板展开时 alpha 混合面积大,真实 GPU 渲染耗时可到 20-30ms;glFinish() 会把这段耗时
    // 完整挡在 CPU 前面(打掉 CPU/GPU 流水线),导致帧率跟着 GPU 忙碌程度硬掉到 30fps。
    // eglSwapBuffers 自身已经通过 EGL 内部 fence 保证正确同步,不需要这里再插一次全流水线阻塞。
    if (!eglSwapBuffers(m_EglDisplay, m_EglSurface)) {
        const EGLint err = eglGetError();
        __android_log_print(ANDROID_LOG_WARN, "TitanSurface",
                            "eglSwapBuffers failed err=0x%x", err);
        if (!RecoverFromEglError(err)) {
            RequestRecreate();
            return false;
        }
    }
    return true;
}

void OpenGLGraphics::PrepareShutdown() {
    EnsureCurrent();
    ImGui_ImplOpenGL3_Shutdown();
}

void OpenGLGraphics::Cleanup() {
    if (m_EglDisplay != EGL_NO_DISPLAY) {
        eglMakeCurrent(m_EglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        DestroyWindowSurface();
        if (m_EglContext != EGL_NO_CONTEXT) {
            eglDestroyContext(m_EglDisplay, m_EglContext);
        }
        if (m_EglInitialized) {
            eglTerminate(m_EglDisplay);
        }
    }
    m_EglDisplay = EGL_NO_DISPLAY;
    m_EglSurface = EGL_NO_SURFACE;
    m_EglContext = EGL_NO_CONTEXT;
    m_EglConfig = nullptr;
    m_EglInitialized = false;
    ClearRecreateRequest();
}

BaseTexData *OpenGLGraphics::LoadTexture(BaseTexData *tex, void *pixel_data) {
    if (!EnsureCurrent()) {
        return nullptr;
    }
    auto tex_data = new OpenglTextureData();
    tex_data->Width = tex->Width;
    tex_data->Height = tex->Height;
    tex_data->Channels = tex->Channels;

    GLuint textureId;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tex_data->Width, tex_data->Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel_data);
    tex_data->DS = (void *) (intptr_t) textureId;
    return tex_data;
}

void OpenGLGraphics::RemoveTexture(BaseTexData *tex) {
    if (tex == nullptr) {
        return;
    }
    auto tex_data = (OpenglTextureData *) tex;
    auto textureId = (GLuint) (intptr_t) tex_data->DS;
    if (textureId != 0 && EnsureCurrent()) {
        glDeleteTextures(1, &textureId);
    }
    delete tex_data;
}

bool OpenGLGraphics::CreateWindowSurface() {
    if (m_EglDisplay == EGL_NO_DISPLAY || m_EglConfig == nullptr || m_Window == nullptr) {
        return false;
    }
    m_EglSurface = eglCreateWindowSurface(m_EglDisplay, m_EglConfig, m_Window, nullptr);
    return m_EglSurface != EGL_NO_SURFACE;
}

void OpenGLGraphics::DestroyWindowSurface() {
    if (m_EglDisplay != EGL_NO_DISPLAY && m_EglSurface != EGL_NO_SURFACE) {
        eglDestroySurface(m_EglDisplay, m_EglSurface);
    }
    m_EglSurface = EGL_NO_SURFACE;
}

bool OpenGLGraphics::EnsureCurrent() {
    if (m_EglDisplay == EGL_NO_DISPLAY || m_EglSurface == EGL_NO_SURFACE ||
        m_EglContext == EGL_NO_CONTEXT) {
        RequestRecreate();
        return false;
    }
    if (eglGetCurrentContext() == m_EglContext &&
        eglGetCurrentSurface(EGL_DRAW) == m_EglSurface &&
        eglGetCurrentSurface(EGL_READ) == m_EglSurface) {
        return true;
    }
    if (eglMakeCurrent(m_EglDisplay, m_EglSurface, m_EglSurface, m_EglContext)) {
        return true;
    }
    const EGLint err = eglGetError();
    __android_log_print(ANDROID_LOG_WARN, "TitanSurface",
                        "eglMakeCurrent failed err=0x%x", err);
    if (!RecoverFromEglError(err)) {
        RequestRecreate();
        return false;
    }
    return eglMakeCurrent(m_EglDisplay, m_EglSurface, m_EglSurface, m_EglContext);
}

bool OpenGLGraphics::RecoverFromEglError(EGLint error) {
    if (error == EGL_BAD_SURFACE || error == EGL_BAD_NATIVE_WINDOW) {
        DestroyWindowSurface();
        if (!CreateWindowSurface()) {
            __android_log_print(ANDROID_LOG_WARN, "TitanSurface",
                                "OpenGL surface recreate failed err=0x%x", eglGetError());
            return false;
        }
        if (!eglMakeCurrent(m_EglDisplay, m_EglSurface, m_EglSurface, m_EglContext)) {
            __android_log_print(ANDROID_LOG_WARN, "TitanSurface",
                                "OpenGL surface make-current failed err=0x%x", eglGetError());
            DestroyWindowSurface();
            return false;
        }
        EGLint surface_w = 0;
        EGLint surface_h = 0;
        if (eglQuerySurface(m_EglDisplay, m_EglSurface, EGL_WIDTH, &surface_w) &&
            eglQuerySurface(m_EglDisplay, m_EglSurface, EGL_HEIGHT, &surface_h) &&
            surface_w > 0 && surface_h > 0) {
            m_Width = (float)surface_w;
            m_Height = (float)surface_h;
            glViewport(0, 0, surface_w, surface_h);
        }
        return true;
    }
    if (error == EGL_CONTEXT_LOST || error == EGL_BAD_CONTEXT || error == EGL_BAD_DISPLAY) {
        RequestRecreate();
    }
    return false;
}
