#pragma once
#include "asset/asset_manager.hpp"
#include "core/helpers/gpu.hpp"

struct ClipmapCamera {
    mat4 inv_view_proj;
    mat4 view_proj;
    vec3 camera_pos;
    f32  padding;
    vec2 resolution;
};

struct Voxelizer {
    static std::optional<Voxelizer> Create(AssetManager& asset_manager, SDL_GPUTextureFormat render_target_format, SDL_GPUTextureFormat depth_target_format);

    void ProcessRenderList(SDL_GPUCommandBuffer* command_buffer, vec3 clipmap_center, const RenderList& render_list);
    void GenerateImGui();
    void RenderClipmap(SDL_GPUCommandBuffer* command_buffer, SDL_GPURenderPass* render_pass, const ClipmapCamera& camera);
private:
    // Accumulation buffer: 10 floats per voxel (normal xyz, albedo rgb, emissive rgb, count)
    GPUBuffer m_accum;

    // Final clipmap textures
    GPUTextureEx m_clipmap_albedo;
    GPUTextureEx m_clipmap_normal;
    GPUTextureEx m_clipmap_emissive;

    GPUSampler m_clipmap_sampler;

    AssetRef<GPUComputePipelineEx>  m_clear;
    AssetRef<GPUComputePipelineEx>  m_voxelize;
    AssetRef<GPUComputePipelineEx>  m_normalize;
    AssetRef<GPUGraphicsPipelineEx> m_raymarch;

    ivec3 m_clipmap_size = vec3(48, 28, 48);
    float m_voxel_world_size = 0.25f;
    ivec3 m_allocated_size = ivec3(0);
};
