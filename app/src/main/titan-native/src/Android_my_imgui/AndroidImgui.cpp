#include <android/native_window.h>
#include "AndroidImgui.h"
#include "imgui.h"
#include "my_imgui_impl_android.h"
#include "TouchHelperA.h"
#include "stb_image.h"

bool AndroidImgui::Init_Render(ANativeWindow *window, float width, float height) {
    if (window == nullptr || width <= 0.0f || height <= 0.0f) {
        return false;
    }
    if (m_Initialized) {
        Shutdown();
    }
    m_Window = window;
    m_Width = width;
    m_Height = height;
    m_RecreateRequested = false;

    ANativeWindow_acquire(window);
    if (!Create()) {
        Cleanup();
        ANativeWindow_release(m_Window);
        m_Window = nullptr;
        return false;
    }

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();

    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.DisplaySize = {width, height};
    My_ImGui_ImplAndroid_Init(window);
    Setup();
    m_Initialized = true;
    return true;
}

bool AndroidImgui::NewFrame(bool resize) {
    if (!PrepareFrame(resize)) {
        return false;
    }
    My_ImGui_ImplAndroid_NewFrame(resize);
    Touch::UpdateImGuiInput();
    ImGui::NewFrame();
    return true;
}

bool AndroidImgui::EndFrame() {
    ImGui::Render();
    return Render(ImGui::GetDrawData());
}

void AndroidImgui::Shutdown() {
    if (!m_Initialized) {
        m_Textures.clear();
        m_Window = nullptr;
        m_Width = 0.0f;
        m_Height = 0.0f;
        m_RecreateRequested = false;
        return;
    }
    for (auto &texture: m_Textures) {
        if (texture != nullptr) {
            RemoveTexture(texture);
        }
    }
    m_Textures.clear();
    PrepareShutdown();
    My_ImGui_ImplAndroid_Shutdown();
    ImGui::DestroyContext();
    Cleanup();
    if (m_Window != nullptr) {
        ANativeWindow_release(m_Window);
        m_Window = nullptr;
    }
    m_Width = 0.0f;
    m_Height = 0.0f;
    m_Initialized = false;
    m_RecreateRequested = false;
}

TextureInfo AndroidImgui::LoadTextureData(const std::function<unsigned char *(BaseTexData *)> &loadFunc) {
    TextureInfo ret_data{0};
    BaseTexData tex_data{};

    tex_data.Channels = 4;
    unsigned char *image_data = loadFunc(&tex_data);
    if (image_data == nullptr)
        return ret_data;

    auto result = LoadTexture(&tex_data, image_data);

    stbi_image_free(image_data);

    if (result != NULL) {
        m_Textures.push_back(result);
    }
    if (result == NULL || result->DS == nullptr || result->Width <= 0 || result->Height <= 0) {
        return ret_data;
    }
    ret_data.DS = (unsigned long long)result->DS;
    ret_data.w = result->Width;
    ret_data.h = result->Height;
    ret_data.handle = result;
    //delete(result);
    return ret_data;
}

TextureInfo AndroidImgui::LoadTextureFromFile(const char *filepath) {
    return LoadTextureData([filepath](BaseTexData *tex_data) {
        return stbi_load(filepath, &tex_data->Width, &tex_data->Height, nullptr, tex_data->Channels);
    });
}

TextureInfo AndroidImgui::LoadTextureFromMemory(void *data, int len) {
    return LoadTextureData([data, len](BaseTexData *tex_data) {
        return stbi_load_from_memory(static_cast<const stbi_uc *>(data), len, &tex_data->Width, &tex_data->Height, nullptr, tex_data->Channels);
    });
}

void AndroidImgui::DeleteTexture(BaseTexData *tex_data) {
    if (tex_data == nullptr) {
        return;
    }
    RemoveTexture(tex_data);
    auto it = std::find(m_Textures.begin(), m_Textures.end(), tex_data);
    if (it != m_Textures.end()) {
        m_Textures.erase(it);
    }
}
