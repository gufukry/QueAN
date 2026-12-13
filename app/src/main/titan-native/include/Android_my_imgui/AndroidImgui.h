#ifndef ANDROIDIMGUI_ANDROIDIMGUI_H
#define ANDROIDIMGUI_ANDROIDIMGUI_H

#include <memory>
#include <functional>
#include <vector>


struct ANativeWindow;
struct ImDrawData;

struct BaseTexData {
    void *DS = nullptr;
    int Width = 0;
    int Height = 0;
    int Channels = 0;

    BaseTexData() = default;

    BaseTexData(BaseTexData &other) = default;
};

struct TextureInfo {
    unsigned long long DS = 0;
    int w = 0;
    int h = 0;
    BaseTexData *handle = nullptr;
};

class AndroidImgui {
protected:
    ANativeWindow *m_Window = nullptr;
    float m_Width = 0.0f;
    float m_Height = 0.0f;
    bool m_Initialized = false;
    bool m_RecreateRequested = false;

    std::vector<BaseTexData *> m_Textures;
    void RequestRecreate() { m_RecreateRequested = true; }
public:
    char RenderName[16]{};

public:
    AndroidImgui() = default;

    virtual ~AndroidImgui() = default;

    bool Init_Render(ANativeWindow *window, float width, float height);

    bool NewFrame(bool resize = false);

    bool EndFrame();

    void Shutdown();
    bool NeedsRecreate() const { return m_RecreateRequested; }
    void ClearRecreateRequest() { m_RecreateRequested = false; }
    TextureInfo LoadTextureFromFile(const char *filepath);

    TextureInfo LoadTextureFromMemory(void *data, int len);
    void DeleteTexture(BaseTexData *tex_data);
    
private:
    TextureInfo LoadTextureData(const std::function<unsigned char *(BaseTexData *)> &loadFunc);

    virtual bool Create() = 0;

    virtual void Setup() = 0;

    virtual bool PrepareFrame(bool resize) = 0;

    virtual bool Render(ImDrawData *drawData) = 0;

    virtual void PrepareShutdown() = 0;

    virtual void Cleanup() = 0;

    virtual BaseTexData *LoadTexture(BaseTexData *tex_data, void *pixel_data) = 0;

    virtual void RemoveTexture(BaseTexData *tex_data) = 0;
};


#endif //ANDROIDIMGUI_ANDROIDIMGUI_H
