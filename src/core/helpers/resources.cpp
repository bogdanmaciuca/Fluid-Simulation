#include "resources.hpp"

#include "core/log.hpp"

SDL_GPUDevice* g_device;
SDL_Window*    g_window;

GPUContext::GPUContext(const std::string& title, int width, int height) {
    // Window
    g_window = SDL_CreateWindow(title.c_str(), width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED);
    if (g_window == nullptr) {
        LogError("Could not create window: {}. Exitting.", SDL_GetError());
        exit(1);
    }

    // GPU device
    SDL_PropertiesID device_properties = SDL_CreateProperties();
    SDL_SetBooleanProperty(device_properties, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, GPH_DEBUG);
    SDL_SetBooleanProperty(device_properties, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_SPIRV_BOOLEAN, true);
    g_device = SDL_CreateGPUDeviceWithProperties(device_properties);
    if (g_device == nullptr) {
        LogError("Could not create GPU device: {}. Exitting.", SDL_GetError());
        exit(1);
    }
    SDL_DestroyProperties(device_properties);


    // Claim window for GPU device
    if (!SDL_ClaimWindowForGPUDevice(g_device, g_window)) {
        LogError("Could not claim window for GPU device: {}", SDL_GetError());
    }
}

GPUContext::~GPUContext() {
    SDL_ReleaseWindowFromGPUDevice(g_device, g_window);
    SDL_WaitForGPUIdle(g_device);
    SDL_DestroyGPUDevice(g_device);
}

