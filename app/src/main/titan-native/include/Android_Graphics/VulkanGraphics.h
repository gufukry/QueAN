
#ifndef ANDROIDIMGUI_VULKANGRAPHICS_H
#define ANDROIDIMGUI_VULKANGRAPHICS_H


#include <memory>
#include <vector>
#include "vulkan_wrapper.h"
#include "AndroidImgui.h"
#include "imgui_impl_vulkan.h"

class VulkanGraphics : public AndroidImgui {
private:
    struct VulkanTextureData : BaseTexData {
        VkImageView ImageView = VK_NULL_HANDLE;
        VkImage Image = VK_NULL_HANDLE;
        VkDeviceMemory ImageMemory = VK_NULL_HANDLE;
        VkSampler Sampler = VK_NULL_HANDLE;
        VkBuffer UploadBuffer = VK_NULL_HANDLE;
        VkDeviceMemory UploadBufferMemory = VK_NULL_HANDLE;
        bool UploadPending = true;
        bool UploadRecorded = false;
    };

    VkAllocationCallbacks *m_Allocator = nullptr;
    VkInstance m_Instance = VK_NULL_HANDLE;
    VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
    VkDevice m_Device = VK_NULL_HANDLE;
    uint32_t m_QueueFamily = (uint32_t) -1;
    VkQueue m_Queue = VK_NULL_HANDLE;
    VkPipelineCache m_PipelineCache = VK_NULL_HANDLE;
    VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;

    std::unique_ptr<ImGui_ImplVulkanH_Window> wd{};
    int m_MinImageCount = 2;
    bool m_SwapChainRebuild = false;
    uint32_t m_ResizeStableFrames = 0;
    uint32_t m_TransientAcquireSkips = 0;
    bool m_HadDrawableLastFrame = false;

    int m_LastWidth = 0;
    int m_LastHeight = 0;
    int m_PendingRebuildWidth = 0;
    int m_PendingRebuildHeight = 0;
public:
    VulkanGraphics() {
		snprintf(RenderName, sizeof(RenderName), "Vulkan");
    }
    bool Create() override;

    void Setup() override;

    bool PrepareFrame(bool resize) override;

    bool Render(ImDrawData *drawData) override;
    void PrepareShutdown() override;

    void Cleanup() override;

    BaseTexData *LoadTexture(BaseTexData *tex_data, void *pixel_data) override;

    void RemoveTexture(BaseTexData *tex_data) override;

private:
    VkPhysicalDevice SetupVulkan_SelectPhysicalDevice();

    uint32_t findMemoryType(uint32_t type_filter, VkMemoryPropertyFlags properties);

    void RecordPendingTextureUploads(VkCommandBuffer command_buffer);
    void CommitRecordedTextureUploads(uint32_t frame_index);
    void CancelRecordedTextureUploads();
    void RetireCompletedTextureUploads(uint32_t frame_index);
    void UntrackTextureUpload(VulkanTextureData* texture);
    void DestroyUploadStorage(VulkanTextureData* texture);

    std::vector<VulkanTextureData*> m_RecordedTextureUploads;
    std::vector<std::vector<VulkanTextureData*>> m_TextureUploadRetire;
};

#endif
