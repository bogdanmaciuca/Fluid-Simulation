#pragma once
#include "asset/asset_manager.hpp"
#include "core/helpers/gpu.hpp"

struct Voxelizer {
    static std::optional<Voxelizer> Create(AssetManager& asset_manager);

    void ProcessRenderList(SDL_GPUCommandBuffer* command_buffer, vec3 clipmap_center, const RenderList& render_list);

    void GenerateImGui();
private:
    GPUTextureEx                    m_clipmap;
    AssetRef<GPUComputePipelineEx>  m_clear;
    AssetRef<GPUComputePipelineEx>  m_voxelize;
    ivec3                           m_clipmap_size = vec3(64, 32, 64);
    float                           m_voxel_world_size = 0.25f;
};

