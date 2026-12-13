#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <dlfcn.h>
#include "VulkanGraphics.h"
#include "imgui_impl_vulkan.h"
#include <vulkan/vulkan_android.h>
#include <android/native_window.h>
#include <unistd.h>
#include <android/log.h>

namespace {
constexpr uint32_t kResizeStableFrames = 3;
constexpr uint32_t kTransientAcquireRebuildThreshold = 8;
constexpr uint64_t kAcquireTimeoutNs = 25ULL * 1000ULL * 1000ULL;
constexpr uint64_t kFenceTimeoutNs = 100ULL * 1000ULL * 1000ULL;

bool LogVkFailure(const char* op, VkResult err) {
    if (err == VK_SUCCESS) {
        return false;
    }
    __android_log_print(ANDROID_LOG_ERROR, "TitanVulkan", "%s failed: VkResult=%d", op, err);
    return true;
}
}

#ifndef NDEBUG

static void check_vk_result(VkResult err) {
    if (err == 0)
        return;
    fprintf(stderr, "[vulkan] Error: VkResult = %d\n", err);
    if (err < 0)
        abort();
}

#else

static void check_vk_result(VkResult err) {

}

#endif

VkPhysicalDevice VulkanGraphics::SetupVulkan_SelectPhysicalDevice() {
    uint32_t gpu_count = 0;
    VkResult err = vkEnumeratePhysicalDevices(m_Instance, &gpu_count, nullptr);
    if (LogVkFailure("vkEnumeratePhysicalDevices(count)", err) || gpu_count == 0) {
        return VK_NULL_HANDLE;
    }

    ImVector<VkPhysicalDevice> gpus;
    gpus.resize(gpu_count);
    err = vkEnumeratePhysicalDevices(m_Instance, &gpu_count, gpus.Data);
    if (LogVkFailure("vkEnumeratePhysicalDevices(list)", err)) {
        return VK_NULL_HANDLE;
    }

    for (VkPhysicalDevice &device: gpus) {
        VkPhysicalDeviceProperties properties;
        vkGetPhysicalDeviceProperties(device, &properties);
        if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
            return device;
    }

    if (gpu_count > 0)
        return gpus[0];
    return VK_NULL_HANDLE;
}

bool VulkanGraphics::Create() {
    if (InitVulkan() != 1) {
        __android_log_print(ANDROID_LOG_ERROR, "TitanVulkan",
                            "Vulkan loader is not available: %s", dlerror());
        return false;
    }

    wd = std::make_unique<ImGui_ImplVulkanH_Window>();
    m_HadDrawableLastFrame = false;

    static void* s_libvulkan = nullptr;
    if (!s_libvulkan) {
        s_libvulkan = dlopen("libvulkan.so", RTLD_NOW);
    }
    if (!s_libvulkan) {
        __android_log_print(ANDROID_LOG_ERROR, "TitanVulkan",
                            "dlopen(libvulkan.so) failed: %s", dlerror());
        return false;
    }
    ImGui_ImplVulkan_LoadFunctions(0, [](const char *function_name, void *handle) -> PFN_vkVoidFunction {
        return reinterpret_cast<PFN_vkVoidFunction>(dlsym(handle, function_name));
    }, s_libvulkan);

    VkResult err;
    {
        const char *instance_extensions[] = {
                "VK_KHR_surface",
                "VK_KHR_android_surface",
        };
        VkApplicationInfo appInfo = {
                .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                .pNext = nullptr,
                .pApplicationName = "pApplicationName",
                .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
                .pEngineName = "pEngineName",
                .engineVersion = VK_MAKE_VERSION(1, 0, 0),
                .apiVersion = VK_MAKE_VERSION(1, 1, 0),
        };
        VkInstanceCreateInfo create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        create_info.pApplicationInfo = &appInfo;
        create_info.enabledExtensionCount = sizeof(instance_extensions) / sizeof(instance_extensions[0]);
        create_info.ppEnabledExtensionNames = instance_extensions;
        err = vkCreateInstance(&create_info, m_Allocator, &m_Instance);
        if (LogVkFailure("vkCreateInstance", err)) {
            return false;
        }
    }

    m_PhysicalDevice = SetupVulkan_SelectPhysicalDevice();
    if (m_PhysicalDevice == VK_NULL_HANDLE) {
        Cleanup();
        return false;
    }

    {
        uint32_t count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &count, nullptr);
        if (count == 0) {
            __android_log_print(ANDROID_LOG_ERROR, "TitanVulkan",
                                "no Vulkan queue family found");
            Cleanup();
            return false;
        }
        ImVector<VkQueueFamilyProperties> queues;
        queues.resize(count);
        vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &count, queues.Data);
        for (uint32_t i = 0; i < count; i++)
            if (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                m_QueueFamily = i;
                break;
            }
        if (m_QueueFamily == (uint32_t) -1) {
            __android_log_print(ANDROID_LOG_ERROR, "TitanVulkan",
                                "no Vulkan graphics queue family found");
            Cleanup();
            return false;
        }
    }

    {
        ImVector<const char *> device_extensions;
        device_extensions.push_back("VK_KHR_swapchain");

        uint32_t properties_count;
        ImVector<VkExtensionProperties> properties;
        vkEnumerateDeviceExtensionProperties(m_PhysicalDevice, nullptr, &properties_count, nullptr);
        properties.resize(properties_count);
        vkEnumerateDeviceExtensionProperties(m_PhysicalDevice, nullptr, &properties_count, properties.Data);
#ifdef VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME
        if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME))
            device_extensions.push_back(VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME);
#endif

        const float queue_priority[] = {1.0f};
        VkDeviceQueueCreateInfo queue_info[1] = {};
        queue_info[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_info[0].queueFamilyIndex = m_QueueFamily;
        queue_info[0].queueCount = 1;
        queue_info[0].pQueuePriorities = queue_priority;
        VkDeviceCreateInfo create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        create_info.queueCreateInfoCount = sizeof(queue_info) / sizeof(queue_info[0]);
        create_info.pQueueCreateInfos = queue_info;
        create_info.enabledExtensionCount = (uint32_t) device_extensions.Size;
        create_info.ppEnabledExtensionNames = device_extensions.Data;
        err = vkCreateDevice(m_PhysicalDevice, &create_info, m_Allocator, &m_Device);
        if (LogVkFailure("vkCreateDevice", err)) {
            Cleanup();
            return false;
        }
        vkGetDeviceQueue(m_Device, m_QueueFamily, 0, &m_Queue);
    }
    {
        VkDescriptorPoolSize pool_sizes[] =
                {
                        {VK_DESCRIPTOR_TYPE_SAMPLER,                1000},
                        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000},
                        {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,          1000},
                        {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          1000},
                        {VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER,   1000},
                        {VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER,   1000},
                        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         1000},
                        {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         1000},
                        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000},
                        {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000},
                        {VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,       1000}
                };
        VkDescriptorPoolCreateInfo pool_info = {};
        pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        pool_info.maxSets = 1000 * IM_ARRAYSIZE(pool_sizes);
        pool_info.poolSizeCount = (uint32_t) IM_ARRAYSIZE(pool_sizes);
        pool_info.pPoolSizes = pool_sizes;
        err = vkCreateDescriptorPool(m_Device, &pool_info, m_Allocator, &m_DescriptorPool);
        if (LogVkFailure("vkCreateDescriptorPool", err)) {
            Cleanup();
            return false;
        }
    }
    {
        VkSurfaceKHR surface;
        VkAndroidSurfaceCreateInfoKHR createInfo{
                .sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR,
                .pNext = nullptr,
                .flags = 0,
                .window = m_Window};

        err = vkCreateAndroidSurfaceKHR(m_Instance, &createInfo, m_Allocator,
                                        &surface);
        if (LogVkFailure("vkCreateAndroidSurfaceKHR", err)) {
            Cleanup();
            return false;
        }
        wd->Surface = surface;

        VkBool32 res;
        vkGetPhysicalDeviceSurfaceSupportKHR(m_PhysicalDevice, m_QueueFamily, wd->Surface, &res);
        if (res != VK_TRUE) {
            __android_log_print(ANDROID_LOG_ERROR, "TitanVulkan",
                                "no WSI support on selected physical device");
            Cleanup();
            return false;
        }
        const VkFormat requestSurfaceImageFormat[] = {VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM,
                                                      VK_FORMAT_B8G8R8_UNORM, VK_FORMAT_R8G8B8_UNORM};
        const VkColorSpaceKHR requestSurfaceColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
        wd->SurfaceFormat = ImGui_ImplVulkanH_SelectSurfaceFormat(m_PhysicalDevice, wd->Surface,
                                                                  requestSurfaceImageFormat,
                                                                  (size_t) IM_ARRAYSIZE(requestSurfaceImageFormat),
                                                                  requestSurfaceColorSpace);

        VkPresentModeKHR present_modes[] = {
            VK_PRESENT_MODE_MAILBOX_KHR,
            VK_PRESENT_MODE_IMMEDIATE_KHR,
            VK_PRESENT_MODE_FIFO_KHR,
        };
        wd->PresentMode = ImGui_ImplVulkanH_SelectPresentMode(m_PhysicalDevice, wd->Surface, &present_modes[0],
                                                              IM_ARRAYSIZE(present_modes));

        IM_ASSERT(m_MinImageCount >= 2);
        ImGui_ImplVulkanH_CreateOrResizeWindow(m_Instance, m_PhysicalDevice, m_Device, wd.get(), m_QueueFamily,
                                               m_Allocator,
                                               (int) m_Width, (int) m_Height, m_MinImageCount, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    }

    return true;
}

void VulkanGraphics::Setup() {
    ImGui_ImplVulkan_InitInfo init_info = {};
    init_info.Instance = m_Instance;
    init_info.PhysicalDevice = m_PhysicalDevice;
    init_info.Device = m_Device;
    init_info.QueueFamily = m_QueueFamily;
    init_info.Queue = m_Queue;
    init_info.PipelineCache = m_PipelineCache;
    init_info.DescriptorPool = m_DescriptorPool;
    init_info.PipelineInfoMain.RenderPass = wd->RenderPass;
    init_info.PipelineInfoMain.Subpass = 0;
    init_info.MinImageCount = m_MinImageCount;
    init_info.ImageCount = wd->ImageCount;
    init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    init_info.Allocator = m_Allocator;
    init_info.CheckVkResultFn = check_vk_result;
    ImGui_ImplVulkan_Init(&init_info);
}

bool VulkanGraphics::PrepareFrame(bool resize) {
    if (m_Device == VK_NULL_HANDLE || wd == nullptr || m_Window == nullptr) {
        RequestRecreate();
        return false;
    }
    const int width = ANativeWindow_getWidth(m_Window);
    const int height = ANativeWindow_getHeight(m_Window);
    if (m_LastWidth == 0 || m_LastHeight == 0) {
        m_LastWidth = width;
        m_LastHeight = height;
    }

    const bool valid_size = width > 0 && height > 0;
    if (!valid_size) {
        return false;
    }
    const bool size_changed = valid_size && (width != m_LastWidth || height != m_LastHeight);
    const bool needs_rebuild = valid_size && (m_SwapChainRebuild || size_changed);
    if (needs_rebuild) {
        if (width == m_PendingRebuildWidth && height == m_PendingRebuildHeight) {
            ++m_ResizeStableFrames;
        } else {
            m_PendingRebuildWidth = width;
            m_PendingRebuildHeight = height;
            m_ResizeStableFrames = 1;
        }

        if (m_ResizeStableFrames >= kResizeStableFrames || m_SwapChainRebuild) {
            if (m_Device != VK_NULL_HANDLE) {
                vkDeviceWaitIdle(m_Device);
            }
            m_LastWidth = width;
            m_LastHeight = height;
            ImGui_ImplVulkan_SetMinImageCount(m_MinImageCount);
            ImGui_ImplVulkanH_CreateOrResizeWindow(m_Instance, m_PhysicalDevice, m_Device, wd.get(),
                                                   m_QueueFamily, m_Allocator, width, height, m_MinImageCount, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
            wd->FrameIndex = 0;
            wd->SemaphoreIndex = 0;
            m_SwapChainRebuild = false;
            m_TransientAcquireSkips = 0;
            m_ResizeStableFrames = 0;
        }
    }
    ImGui_ImplVulkan_NewFrame();
    return true;
}

bool VulkanGraphics::Render(ImDrawData *drawData) {
    const bool has_drawable =
        drawData != nullptr &&
        drawData->CmdListsCount > 0 &&
        drawData->TotalVtxCount > 0 &&
        drawData->TotalIdxCount > 0;
    // Once a visible frame has been presented, submit exactly one transparent frame when
    // drawable work disappears. This clears stale menu/ESP pixels without paying an acquire,
    // command-buffer submit and present on every later idle tick.
    if (!has_drawable && !m_HadDrawableLastFrame) {
        return true;
    }
    if (m_Device == VK_NULL_HANDLE || wd == nullptr || m_Window == nullptr) {
        RequestRecreate();
        return false;
    }
    if (wd->Swapchain == VK_NULL_HANDLE ||
        wd->Frames.Size <= 0 || wd->Frames.Data == nullptr ||
        wd->FrameSemaphores.Size <= 0 || wd->FrameSemaphores.Data == nullptr ||
        wd->SemaphoreCount <= 0) {
        m_SwapChainRebuild = true;
        return false;
    }
    if (wd->SemaphoreIndex >= (uint32_t)wd->FrameSemaphores.Size) {
        wd->SemaphoreIndex = 0;
    }
    VkResult err;

    VkSemaphore image_acquired_semaphore = wd->FrameSemaphores[wd->SemaphoreIndex].ImageAcquiredSemaphore;
    VkSemaphore render_complete_semaphore = wd->FrameSemaphores[wd->SemaphoreIndex].RenderCompleteSemaphore;
    err = vkAcquireNextImageKHR(m_Device, wd->Swapchain, kAcquireTimeoutNs, image_acquired_semaphore, VK_NULL_HANDLE,
                                &wd->FrameIndex);
    if (err == VK_ERROR_OUT_OF_DATE_KHR) {
        m_SwapChainRebuild = true;
        return false;
    }
    const bool acquire_suboptimal = err == VK_SUBOPTIMAL_KHR;
    if (!acquire_suboptimal && (err == VK_TIMEOUT || err == VK_NOT_READY)) {
        ++m_TransientAcquireSkips;
        if (m_TransientAcquireSkips >= kTransientAcquireRebuildThreshold) {
            m_SwapChainRebuild = true;
            return false;
        }
        return true;
    }
    if (err != VK_SUCCESS && !acquire_suboptimal) {
        m_SwapChainRebuild = true;
        return false;
    }
    m_TransientAcquireSkips = 0;
    if (wd->FrameIndex >= (uint32_t)wd->Frames.Size) {
        __android_log_print(ANDROID_LOG_WARN, "TitanSurface",
                            "invalid Vulkan frame index=%u frameCount=%d",
                            wd->FrameIndex, wd->Frames.Size);
        m_SwapChainRebuild = true;
        return false;
    }

    ImGui_ImplVulkanH_Frame *fd = &wd->Frames[wd->FrameIndex];
    {
        err = vkWaitForFences(m_Device, 1, &fd->Fence, VK_TRUE, kFenceTimeoutNs);
        if (err == VK_TIMEOUT || err == VK_NOT_READY) {
            __android_log_print(ANDROID_LOG_WARN, "TitanSurface",
                                "vkWaitForFences timeout after acquire: %d", err);
            m_SwapChainRebuild = true;
            return false;
        }
        check_vk_result(err);

        // Upload staging buffers from the previous use of this frame slot are
        // safe to release only after its fence has completed.
        RetireCompletedTextureUploads(wd->FrameIndex);

        err = vkResetFences(m_Device, 1, &fd->Fence);
        check_vk_result(err);
    }
    {
        err = vkResetCommandPool(m_Device, fd->CommandPool, 0);
        check_vk_result(err);
        VkCommandBufferBeginInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        info.flags |= VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        err = vkBeginCommandBuffer(fd->CommandBuffer, &info);
        check_vk_result(err);
    }
    // Texture creation happens during DrawFrame on the render thread. Record
    // pending copies into this frame's command buffer instead of submitting a
    // separate upload and calling vkDeviceWaitIdle for every texture.
    RecordPendingTextureUploads(fd->CommandBuffer);
    {
        wd->ClearValue.color.float32[0] = 0.0f;
        wd->ClearValue.color.float32[1] = 0.0f;
        wd->ClearValue.color.float32[2] = 0.0f;
        wd->ClearValue.color.float32[3] = 0.0f;
        VkRenderPassBeginInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        info.renderPass = wd->RenderPass;
        info.framebuffer = fd->Framebuffer;
        info.renderArea.extent.width = wd->Width;
        info.renderArea.extent.height = wd->Height;
        info.clearValueCount = 1;
        info.pClearValues = &wd->ClearValue;
        vkCmdBeginRenderPass(fd->CommandBuffer, &info, VK_SUBPASS_CONTENTS_INLINE);
    }

    if (has_drawable) {
        ImGui_ImplVulkan_RenderDrawData(drawData, fd->CommandBuffer);
    }

    vkCmdEndRenderPass(fd->CommandBuffer);
    {
        VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        info.waitSemaphoreCount = 1;
        info.pWaitSemaphores = &image_acquired_semaphore;
        info.pWaitDstStageMask = &wait_stage;
        info.commandBufferCount = 1;
        info.pCommandBuffers = &fd->CommandBuffer;
        info.signalSemaphoreCount = 1;
        info.pSignalSemaphores = &render_complete_semaphore;

        err = vkEndCommandBuffer(fd->CommandBuffer);
        if (err != VK_SUCCESS) {
            CancelRecordedTextureUploads();
            check_vk_result(err);
        }
        err = vkQueueSubmit(m_Queue, 1, &info, fd->Fence);
        if (err != VK_SUCCESS) {
            CancelRecordedTextureUploads();
            __android_log_print(ANDROID_LOG_WARN, "TitanSurface",
                                "vkQueueSubmit failed: %d", err);
            m_SwapChainRebuild = true;
            return false;
        }
        CommitRecordedTextureUploads(wd->FrameIndex);
    }

    {
        VkPresentInfoKHR info = {};
        info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        info.waitSemaphoreCount = 1;
        info.pWaitSemaphores = &render_complete_semaphore;
        info.swapchainCount = 1;
        info.pSwapchains = &wd->Swapchain;
        info.pImageIndices = &wd->FrameIndex;
        err = vkQueuePresentKHR(m_Queue, &info);
        if (err == VK_ERROR_OUT_OF_DATE_KHR) {
            m_SwapChainRebuild = true;
            return false;
        }
        const bool present_suboptimal = err == VK_SUBOPTIMAL_KHR;
        if (err != VK_SUCCESS && !present_suboptimal) {
            __android_log_print(ANDROID_LOG_WARN, "TitanSurface", "vkQueuePresentKHR failed: %d", err);
            m_SwapChainRebuild = true;
            return false;
        }
        wd->SemaphoreIndex = (wd->SemaphoreIndex + 1) % wd->SemaphoreCount;
    }
    m_HadDrawableLastFrame = has_drawable;
    return true;
}

void VulkanGraphics::PrepareShutdown() {
    if (m_Device != VK_NULL_HANDLE) {
        VkResult err = vkDeviceWaitIdle(m_Device);
        check_vk_result(err);
    }
    if (ImGui::GetCurrentContext() != nullptr) {
        ImGui_ImplVulkan_Shutdown();
    }
}

void VulkanGraphics::Cleanup() {
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (m_Instance != VK_NULL_HANDLE && m_Device != VK_NULL_HANDLE && wd != nullptr) {
        surface = wd->Surface;
        ImGui_ImplVulkanH_DestroyWindow(m_Instance, m_Device, wd.get(), m_Allocator);
        wd->Surface = VK_NULL_HANDLE;
    }
    if (m_Device != VK_NULL_HANDLE && m_DescriptorPool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(m_Device, m_DescriptorPool, m_Allocator);
    }

    if (m_Device != VK_NULL_HANDLE) {
        vkDestroyDevice(m_Device, m_Allocator);
    }
    if (m_Instance != VK_NULL_HANDLE && surface != VK_NULL_HANDLE && vkDestroySurfaceKHR != nullptr) {
        vkDestroySurfaceKHR(m_Instance, surface, m_Allocator);
    }
    if (m_Instance != VK_NULL_HANDLE) {
        vkDestroyInstance(m_Instance, m_Allocator);
    }
    wd.reset();
    m_Instance = VK_NULL_HANDLE;
    m_PhysicalDevice = VK_NULL_HANDLE;
    m_Device = VK_NULL_HANDLE;
    m_QueueFamily = (uint32_t) -1;
    m_Queue = VK_NULL_HANDLE;
    m_PipelineCache = VK_NULL_HANDLE;
    m_DescriptorPool = VK_NULL_HANDLE;
    m_SwapChainRebuild = false;
    m_LastWidth = 0;
    m_LastHeight = 0;
    m_PendingRebuildWidth = 0;
    m_PendingRebuildHeight = 0;
    m_ResizeStableFrames = 0;
    m_TransientAcquireSkips = 0;
    m_HadDrawableLastFrame = false;
}

uint32_t VulkanGraphics::findMemoryType(uint32_t type_filter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties mem_properties;
    vkGetPhysicalDeviceMemoryProperties(m_PhysicalDevice, &mem_properties);

    for (uint32_t i = 0; i < mem_properties.memoryTypeCount; i++)
        if ((type_filter & (1 << i)) && (mem_properties.memoryTypes[i].propertyFlags & properties) == properties)
            return i;

    return 0xFFFFFFFF; // Unable to find memoryType
}

BaseTexData *VulkanGraphics::LoadTexture(BaseTexData *tex, void *pixel_data) {
    if (tex == nullptr || pixel_data == nullptr || tex->Width <= 0 || tex->Height <= 0 ||
        tex->Channels != 4 || m_Device == VK_NULL_HANDLE || wd == nullptr) {
        __android_log_print(ANDROID_LOG_ERROR, "TitanVulkan", "invalid texture upload state");
        return nullptr;
    }
    auto *tex_data = new VulkanTextureData();
    tex_data->Width = tex->Width;
    tex_data->Height = tex->Height;
    tex_data->Channels = tex->Channels;

    const uint64_t image_size64 = static_cast<uint64_t>(tex_data->Width) *
                                  static_cast<uint64_t>(tex_data->Height) *
                                  static_cast<uint64_t>(tex_data->Channels);
    if (image_size64 == 0 || image_size64 > static_cast<uint64_t>(SIZE_MAX)) {
        delete tex_data;
        return nullptr;
    }
    const size_t image_size = static_cast<size_t>(image_size64);

    auto fail = [&](const char* op, VkResult result) -> BaseTexData* {
        LogVkFailure(op, result);
        RemoveTexture(tex_data);
        return nullptr;
    };

    VkResult err;
    {
        VkImageCreateInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = VK_FORMAT_R8G8B8A8_UNORM;
        info.extent.width = tex_data->Width;
        info.extent.height = tex_data->Height;
        info.extent.depth = 1;
        info.mipLevels = 1;
        info.arrayLayers = 1;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        info.tiling = VK_IMAGE_TILING_OPTIMAL;
        info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        err = vkCreateImage(m_Device, &info, m_Allocator, &tex_data->Image);
        if (err != VK_SUCCESS) return fail("vkCreateImage(texture)", err);
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(m_Device, tex_data->Image, &req);
        VkMemoryAllocateInfo alloc_info = {};
        alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc_info.allocationSize = req.size;
        alloc_info.memoryTypeIndex = findMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (alloc_info.memoryTypeIndex == UINT32_MAX) {
            return fail("findMemoryType(texture)", VK_ERROR_FEATURE_NOT_PRESENT);
        }
        err = vkAllocateMemory(m_Device, &alloc_info, m_Allocator, &tex_data->ImageMemory);
        if (err != VK_SUCCESS) return fail("vkAllocateMemory(texture)", err);
        err = vkBindImageMemory(m_Device, tex_data->Image, tex_data->ImageMemory, 0);
        if (err != VK_SUCCESS) return fail("vkBindImageMemory(texture)", err);
    }

    {
        VkImageViewCreateInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        info.image = tex_data->Image;
        info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        info.format = VK_FORMAT_R8G8B8A8_UNORM;
        info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        info.subresourceRange.levelCount = 1;
        info.subresourceRange.layerCount = 1;
        err = vkCreateImageView(m_Device, &info, m_Allocator, &tex_data->ImageView);
        if (err != VK_SUCCESS) return fail("vkCreateImageView(texture)", err);
    }

    {
        VkSamplerCreateInfo sampler_info{};
        sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        sampler_info.magFilter = VK_FILTER_LINEAR;
        sampler_info.minFilter = VK_FILTER_LINEAR;
        sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT; // outside image bounds just use border color
        sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sampler_info.minLod = -1000;
        sampler_info.maxLod = 1000;
        sampler_info.maxAnisotropy = 1.0f;
        err = vkCreateSampler(m_Device, &sampler_info, m_Allocator, &tex_data->Sampler);
        if (err != VK_SUCCESS) return fail("vkCreateSampler(texture)", err);
    }

    tex_data->DS = reinterpret_cast<void *>(ImGui_ImplVulkan_AddTexture(tex_data->Sampler, tex_data->ImageView,
                                                                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));
    if (tex_data->DS == nullptr) {
        return fail("ImGui_ImplVulkan_AddTexture", VK_ERROR_INITIALIZATION_FAILED);
    }

    {
        VkBufferCreateInfo buffer_info = {};
        buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer_info.size = image_size;
        buffer_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        err = vkCreateBuffer(m_Device, &buffer_info, m_Allocator, &tex_data->UploadBuffer);
        if (err != VK_SUCCESS) return fail("vkCreateBuffer(texture)", err);
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(m_Device, tex_data->UploadBuffer, &req);
        VkMemoryAllocateInfo alloc_info = {};
        alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc_info.allocationSize = req.size;
        alloc_info.memoryTypeIndex = findMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        if (alloc_info.memoryTypeIndex == UINT32_MAX) {
            return fail("findMemoryType(texture upload)", VK_ERROR_FEATURE_NOT_PRESENT);
        }
        err = vkAllocateMemory(m_Device, &alloc_info, m_Allocator, &tex_data->UploadBufferMemory);
        if (err != VK_SUCCESS) return fail("vkAllocateMemory(texture upload)", err);
        err = vkBindBufferMemory(m_Device, tex_data->UploadBuffer, tex_data->UploadBufferMemory, 0);
        if (err != VK_SUCCESS) return fail("vkBindBufferMemory(texture upload)", err);
    }

    {
        void *map = NULL;
        err = vkMapMemory(m_Device, tex_data->UploadBufferMemory, 0, image_size, 0, &map);
        if (err != VK_SUCCESS || map == nullptr) {
            return fail("vkMapMemory(texture upload)",
                        err == VK_SUCCESS ? VK_ERROR_MEMORY_MAP_FAILED : err);
        }
        memcpy(map, pixel_data, image_size);
        VkMappedMemoryRange range[1] = {};
        range[0].sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        range[0].memory = tex_data->UploadBufferMemory;
        range[0].size = VK_WHOLE_SIZE;
        err = vkFlushMappedMemoryRanges(m_Device, 1, range);
        vkUnmapMemory(m_Device, tex_data->UploadBufferMemory);
        if (err != VK_SUCCESS) return fail("vkFlushMappedMemoryRanges(texture upload)", err);
    }

    // The upload buffer is kept alive until the frame fence retires. The copy
    // itself is recorded by RecordPendingTextureUploads before the draw pass.
    return tex_data;
}

void VulkanGraphics::RecordPendingTextureUploads(VkCommandBuffer command_buffer) {
    m_RecordedTextureUploads.clear();
    for (BaseTexData* base : m_Textures) {
        auto* texture = static_cast<VulkanTextureData*>(base);
        if (texture == nullptr || !texture->UploadPending || texture->UploadRecorded ||
            texture->UploadBuffer == VK_NULL_HANDLE || texture->Image == VK_NULL_HANDLE) {
            continue;
        }

        VkImageMemoryBarrier copy_barrier{};
        copy_barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        copy_barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        copy_barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        copy_barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        copy_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        copy_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        copy_barrier.image = texture->Image;
        copy_barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        copy_barrier.subresourceRange.levelCount = 1;
        copy_barrier.subresourceRange.layerCount = 1;
        vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_HOST_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0,
                             nullptr, 1, &copy_barrier);

        VkBufferImageCopy region{};
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.layerCount = 1;
        region.imageExtent.width = texture->Width;
        region.imageExtent.height = texture->Height;
        region.imageExtent.depth = 1;
        vkCmdCopyBufferToImage(command_buffer, texture->UploadBuffer, texture->Image,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

        VkImageMemoryBarrier use_barrier{};
        use_barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        use_barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        use_barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        use_barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        use_barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        use_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        use_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        use_barrier.image = texture->Image;
        use_barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        use_barrier.subresourceRange.levelCount = 1;
        use_barrier.subresourceRange.layerCount = 1;
        vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr,
                             0, nullptr, 1, &use_barrier);

        texture->UploadRecorded = true;
        m_RecordedTextureUploads.push_back(texture);
    }
}

void VulkanGraphics::CommitRecordedTextureUploads(uint32_t frame_index) {
    if (m_TextureUploadRetire.size() <= frame_index) {
        m_TextureUploadRetire.resize(frame_index + 1);
    }
    for (VulkanTextureData* texture : m_RecordedTextureUploads) {
        if (texture == nullptr || !texture->UploadRecorded) continue;
        texture->UploadRecorded = false;
        texture->UploadPending = false;
        m_TextureUploadRetire[frame_index].push_back(texture);
    }
    m_RecordedTextureUploads.clear();
}

void VulkanGraphics::CancelRecordedTextureUploads() {
    for (VulkanTextureData* texture : m_RecordedTextureUploads) {
        if (texture != nullptr) texture->UploadRecorded = false;
    }
    m_RecordedTextureUploads.clear();
}

void VulkanGraphics::RetireCompletedTextureUploads(uint32_t frame_index) {
    if (frame_index >= m_TextureUploadRetire.size()) return;
    auto retired = std::move(m_TextureUploadRetire[frame_index]);
    m_TextureUploadRetire[frame_index].clear();
    for (VulkanTextureData* texture : retired) {
        if (texture != nullptr && !texture->UploadPending && !texture->UploadRecorded) {
            DestroyUploadStorage(texture);
        }
    }
}

void VulkanGraphics::UntrackTextureUpload(VulkanTextureData* texture) {
    auto erase_ptr = [texture](auto& list) {
        list.erase(std::remove(list.begin(), list.end(), texture), list.end());
    };
    erase_ptr(m_RecordedTextureUploads);
    for (auto& list : m_TextureUploadRetire) erase_ptr(list);
}

void VulkanGraphics::DestroyUploadStorage(VulkanTextureData* texture) {
    if (texture == nullptr || m_Device == VK_NULL_HANDLE) return;
    if (texture->UploadBuffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(m_Device, texture->UploadBuffer, m_Allocator);
        texture->UploadBuffer = VK_NULL_HANDLE;
    }
    if (texture->UploadBufferMemory != VK_NULL_HANDLE) {
        vkFreeMemory(m_Device, texture->UploadBufferMemory, m_Allocator);
        texture->UploadBufferMemory = VK_NULL_HANDLE;
    }
}

void VulkanGraphics::RemoveTexture(BaseTexData *tex) {
    auto *tex_data = static_cast<VulkanTextureData *>(tex);
    if (tex_data == nullptr) {
        return;
    }
    UntrackTextureUpload(tex_data);
    if (m_Device != VK_NULL_HANDLE && !tex_data->UploadPending) {
        vkDeviceWaitIdle(m_Device);
    }
    if (tex_data->DS != nullptr) {
        ImGui_ImplVulkan_RemoveTexture(static_cast<VkDescriptorSet>(tex_data->DS));
        tex_data->DS = nullptr;
    }
    DestroyUploadStorage(tex_data);
    if (tex_data->Sampler != VK_NULL_HANDLE) {
        vkDestroySampler(m_Device, tex_data->Sampler, m_Allocator);
        tex_data->Sampler = VK_NULL_HANDLE;
    }
    if (tex_data->ImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(m_Device, tex_data->ImageView, m_Allocator);
        tex_data->ImageView = VK_NULL_HANDLE;
    }
    if (tex_data->Image != VK_NULL_HANDLE) {
        vkDestroyImage(m_Device, tex_data->Image, m_Allocator);
        tex_data->Image = VK_NULL_HANDLE;
    }
    if (tex_data->ImageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(m_Device, tex_data->ImageMemory, m_Allocator);
        tex_data->ImageMemory = VK_NULL_HANDLE;
    }
    delete tex_data;
}
