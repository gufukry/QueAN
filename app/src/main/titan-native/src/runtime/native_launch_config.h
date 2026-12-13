#pragma once

#include "GraphicsManager.h"
#include "kernel_driver.h"

namespace titan::runtime {

struct NativeLaunchConfig {
    bool block_recording = false;
    bool mirror_display_enabled = false;
    bool radar_enabled = false;
    GraphicsManager::GraphicsAPI graphics_api = GraphicsManager::OPENGL;
    driver::KernelDriverConfig driver{};
};

NativeLaunchConfig LoadNativeLaunchConfig(int argc, char* const argv[]);

}  // namespace titan::runtime
